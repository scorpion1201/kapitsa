#include "server/pre_route.h"

#include "server/engine_view.h"
#include "server/ws_upgrade.h"

#include <cctype>
#include <cstdint>

namespace ni::server {

namespace {

// The Host header's name without its port, in lower case and without a trailing dot: "127.0.0.1", "localhost",
// "[::1]", "macbook-pro.local"
std::string host_name(const std::string& host_port) {
  std::string h = !host_port.empty() && host_port[0] == '[' ? host_port.substr(0, host_port.find(']') + 1)
                                                            : host_port.substr(0, host_port.find(':'));
  for (char& c : h) c = char(tolower(static_cast<unsigned char>(c)));
  if (!h.empty() && h.back() == '.') h.pop_back();
  return h;
}

bool loopback_name(const std::string& h) { return h == "127.0.0.1" || h == "localhost" || h == "[::1]"; }

bool ipv4_literal(const std::string& h) {
  int dots = 0, digits = 0;
  for (char c : h) {
    if (c == '.') {
      if (!digits) return false;
      ++dots, digits = 0;
    } else if (c >= '0' && c <= '9') {
      if (++digits > 3) return false;
    } else {
      return false;
    }
  }
  return dots == 3 && digits > 0;
}

// What another Mac on the network reaches this one by: an IP address, a Bonjour .local name or a bare host name. A
// web page's own domain, pointed at this Mac by its DNS (rebinding), has a dot and is none of these.
bool network_name(const std::string& h) {
  if (loopback_name(h) || ipv4_literal(h)) return true;
  if (h.size() > 2 && h.front() == '[' && h.back() == ']') return true;
  if (h.size() > 6 && h.compare(h.size() - 6, 6, ".local") == 0) return true;
  return !h.empty() && h.find('.') == std::string::npos;
}

// in time that does not depend on where the two differ
bool same_key(const std::string& a, const std::string& b) {
  unsigned char d = a.size() != b.size();
  for (size_t i = 0; i < a.size() && i < b.size(); ++i) d |= static_cast<unsigned char>(a[i] ^ b[i]);
  return d == 0;
}

void refuse(const httplib::Request& req, httplib::Response& res, int status, const std::string& type,
            const std::string& msg) {
  res.status = status;
  res.set_header("Cache-Control", "no-store");
  res.set_header("X-Content-Type-Options", "nosniff");
  std::string m;  // (the message is ours: no quote or backslash to escape)
  for (char c : msg) m += c == '"' ? '\'' : c;
  if (req.path.rfind("/v1/messages", 0) == 0)  // (api::messages_error's form, as a literal: this unit links alone)
    res.set_content(R"({"type":"error","error":{"type":")" + (status == 401 ? std::string("authentication_error")
                                                                            : std::string("permission_error")) +
                        R"(","message":")" + m + R"("}})",
                    "application/json");
  else
    res.set_content(R"({"error":{"message":")" + m + R"(","type":")" + type + R"("}})", "application/json");
}

}  // namespace

std::string request_refusal(const httplib::Request& req, bool loopback_only) {
  const std::string host_port = req.get_header_value("Host");
  if (!host_port.empty()) {  // (an HTTP/1.0 client may send none; every browser sends one)
    const std::string h = host_name(host_port);
    if (loopback_only ? !loopback_name(h) : !network_name(h))
      return loopback_only ? "this server answers http://127.0.0.1, http://localhost or http://[::1] only"
                           : "this server answers its IP address, its .local name or localhost only";
  }
  // A browser names the page a request comes from: only this server's own chat page may call its API. Programs
  // (coding agents, SDKs, curl) send no Origin.
  if (req.has_header("Origin") && req.get_header_value("Origin") != "http://" + host_port)
    return "this server answers its own chat page only, not other web pages";
  // A page elsewhere may still link to the chat page; nothing else answers a cross-site request
  if (req.get_header_value("Sec-Fetch-Site") == "cross-site" && !(req.method == "GET" && req.path == "/"))
    return "this server answers its own chat page only, not other web pages";
  return "";
}

httplib::Server::HandlerResponse pre_route(const httplib::Request& req, httplib::Response& res,
                                           const std::string& api_key, bool loopback_only) {
  // a WebSocket upgrade on /v1/responses (Codex Desktop's probe, #772): 426 before the key check, so the client
  // falls back to HTTP at once instead of retrying a 404 with backoff
  if (refuse_ws_upgrade(req, res)) return httplib::Server::HandlerResponse::Handled;
  // the engine view (docs/control-socket.md, "The engine view"): read-only, this Mac only, and this run's key in
  // place of the API key (src/server/engine_view.h)
  if (const auto gate = engine_gate(req, res)) return *gate;
  // DNS rebinding and other sites' pages: refused before the key, which a page in a browser never has
  if (const std::string why = request_refusal(req, loopback_only); !why.empty()) {
    refuse(req, res, 403, "forbidden", why);
    return httplib::Server::HandlerResponse::Handled;
  }
  // the chat page asks for the key once and sends it with its API calls
  if (api_key.empty() || req.path == "/health" || req.path == "/cluster" ||
      req.path == "/api/version" ||
      (req.method == "GET" && (req.path == "/" || req.path == "/favicon.ico")))
    return httplib::Server::HandlerResponse::Unhandled;
  // OpenAI clients send "Authorization: Bearer KEY", Anthropic ones "x-api-key: KEY" (Claude Code may send both,
  // with an Anthropic key of its own in x-api-key)
  if (same_key(req.get_header_value("Authorization"), "Bearer " + api_key) ||
      same_key(req.get_header_value("x-api-key"), api_key))
    return httplib::Server::HandlerResponse::Unhandled;
  refuse(req, res, 401, "auth_error", "invalid api key");
  return httplib::Server::HandlerResponse::Handled;
}

}  // namespace ni::server
