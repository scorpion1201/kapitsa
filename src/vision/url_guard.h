// Which image URLs kapitsa serve fetches for a request (image.mm): only ones on the public internet. A request's
// image_url is the client's choice, so without this check a client could make this Mac fetch its own services
// (127.0.0.1), the router's admin page or a host behind a VPN, and read back what they answered (server-side request
// forgery). The host is resolved, so every spelling of an address counts ("2130706433" and "0x7f.1" are 127.0.0.1),
// and the same check runs on every redirect. Header-only: it needs only POSIX, and tools can test it alone.
#pragma once

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>

namespace ni::vision {

// An IPv4 address (in host order) that only a private network, this Mac or nobody reaches
inline bool private_ipv4(uint32_t a) {
  const uint32_t b0 = a >> 24, b1 = (a >> 16) & 0xff;
  return b0 == 0 || b0 == 10 || b0 == 127 || b0 >= 224 ||       // this network, private, loopback, multicast, reserved
         (b0 == 100 && b1 >= 64 && b1 <= 127) ||                 // carrier-grade NAT (100.64.0.0/10)
         (b0 == 169 && b1 == 254) ||                             // link-local
         (b0 == 172 && b1 >= 16 && b1 <= 31) ||                  // private
         (b0 == 192 && b1 == 168) ||                             // private
         (b0 == 192 && b1 == 0 && ((a >> 8) & 0xff) == 0) ||     // IETF protocol assignments (192.0.0.0/24)
         (b0 == 198 && (b1 == 18 || b1 == 19));                  // benchmarking (198.18.0.0/15)
}

inline bool private_ipv6(const uint8_t* p) {
  static const uint8_t zero[16] = {};
  if (std::memcmp(p, zero, 15) == 0 && (p[15] == 0 || p[15] == 1)) return true;  // :: and ::1
  if ((p[0] & 0xfe) == 0xfc) return true;                                           // unique local (fc00::/7)
  if (p[0] == 0xfe && (p[1] & 0xc0) == 0x80) return true;                           // link-local (fe80::/10)
  if (p[0] == 0xff) return true;                                                    // multicast
  static const uint8_t mapped[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};      // ::ffff:a.b.c.d
  static const uint8_t nat64[12] = {0, 0x64, 0xff, 0x9b, 0, 0, 0, 0, 0, 0, 0, 0};   // 64:ff9b::a.b.c.d
  if (std::memcmp(p, mapped, 12) == 0 || std::memcmp(p, nat64, 12) == 0 || std::memcmp(p, zero, 12) == 0)
    return private_ipv4(uint32_t(p[12]) << 24 | uint32_t(p[13]) << 16 | uint32_t(p[14]) << 8 | p[15]);
  return false;
}

// Why `url` is not fetched ("" when it may be): not http(s), a host name that only a local network has, or a host
// that resolves to an address no public server has
inline std::string url_refusal(const std::string& url) {
  std::string lower = url;
  for (char& c : lower) c = char(tolower(static_cast<unsigned char>(c)));
  size_t at;
  if (lower.rfind("http://", 0) == 0) at = 7;
  else if (lower.rfind("https://", 0) == 0) at = 8;
  else return "only http and https URLs are fetched";
  std::string authority = lower.substr(at, lower.find_first_of("/?#", at) - at);
  if (const size_t user = authority.rfind('@'); user != std::string::npos) authority.erase(0, user + 1);
  std::string host;
  if (!authority.empty() && authority[0] == '[') {
    const size_t close = authority.find(']');
    if (close == std::string::npos) return "the URL's host is not valid";
    host = authority.substr(1, close - 1);
  } else {
    host = authority.substr(0, authority.find(':'));
  }
  if (!host.empty() && host.back() == '.') host.pop_back();
  if (host.empty()) return "the URL names no host";
  auto ends = [&](const char* suffix) {
    const size_t n = std::strlen(suffix);
    return host.size() > n && host.compare(host.size() - n, n, suffix) == 0;
  };
  if (host == "localhost" || ends(".localhost") || ends(".local") || ends(".internal") || ends(".lan") ||
      ends(".home.arpa") || (host.find('.') == std::string::npos && host.find(':') == std::string::npos))
    return "its host is on a local network, not the internet";
  addrinfo hints{}, *res = nullptr;
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) return "its host does not resolve";
  bool local = false;
  for (const addrinfo* r = res; r && !local; r = r->ai_next) {
    if (r->ai_family == AF_INET)
      local = private_ipv4(ntohl(reinterpret_cast<const sockaddr_in*>(r->ai_addr)->sin_addr.s_addr));
    else if (r->ai_family == AF_INET6)
      local = private_ipv6(reinterpret_cast<const sockaddr_in6*>(r->ai_addr)->sin6_addr.s6_addr);
    else
      local = true;
  }
  freeaddrinfo(res);
  return local ? "its host is this Mac or a private network, not the internet" : "";
}

}  // namespace ni::vision
