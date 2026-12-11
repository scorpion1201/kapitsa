// What every request to kapitsa serve's HTTP port meets before its route, in order: a WebSocket upgrade on
// /v1/responses refused (426), the engine view's gate (src/server/engine_view.h), the request's own origin (its Host
// and, from a browser, its Origin and Sec-Fetch-Site), then the API key. Its own unit so tools/engine_view_test.cpp
// runs the server's order, not a copy of it.
#pragma once
#include <httplib/httplib.h>

#include <string>

namespace ni::server {

// loopback_only: the server listens on 127.0.0.1, localhost or ::1, so only those names may stand in its Host header.
// Otherwise (--host 0.0.0.0) an IP address, a Bonjour .local name or a bare host name may: what another Mac reaches it
// by. A domain from the internet pointed at this Mac (DNS rebinding) is refused either way.
httplib::Server::HandlerResponse pre_route(const httplib::Request& req, httplib::Response& res,
                                           const std::string& api_key, bool loopback_only = false);

// Why a request from outside this server's own pages is refused ("" when it is not): a Host that is not one of this
// server's names, an Origin other than the page it came from, or a browser's cross-site request to anything but the
// chat page. The engine view (/engine) has its own, stricter check (engine_refusal).
std::string request_refusal(const httplib::Request& req, bool loopback_only);

}  // namespace ni::server
