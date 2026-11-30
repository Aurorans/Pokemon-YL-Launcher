#include "net_lan.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#endif

namespace xdnet::lan {

namespace {
bool isPrivate(const uint8_t* ip) {
  return ip[0] == 10 || (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31) || (ip[0] == 192 && ip[1] == 168);
}
bool usable(const uint8_t* ip) {
  return ip[0] != 0 && ip[0] != 127 && !(ip[0] == 169 && ip[1] == 254) && ip[0] < 224;
}
void add(std::vector<LocalAddress>& out, const uint8_t* ip, const uint8_t* mask, int rank = 0) {
  if (!usable(ip)) return;
  LocalAddress a;
  a.ip.family = 4;
  std::memcpy(a.ip.ip, ip, 4);
  for (auto& x : out)
    if (std::memcmp(x.ip.ip, ip, 4) == 0) return;
  if (mask) {
    uint8_t b[4];
    for (int i = 0; i < 4; i++) b[i] = (uint8_t)(ip[i] | (uint8_t)~mask[i]);
    if (std::memcmp(b, ip, 4) != 0) {
      a.broadcast.family = 4;
      std::memcpy(a.broadcast.ip, b, 4);
    }
  }
  a.privateRange = isPrivate(ip);
  a.rank = rank;
  out.push_back(a);
}
}

std::vector<LocalAddress> localAddresses() {
  std::vector<LocalAddress> out;
#if defined(_WIN32)
  ULONG size = 16 * 1024;
  std::vector<uint8_t> buf;
  ULONG r = ERROR_BUFFER_OVERFLOW;
  for (int tries = 0; tries < 3 && r == ERROR_BUFFER_OVERFLOW; tries++) {
    buf.resize(size);
    r = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_INCLUDE_GATEWAYS, nullptr,
                             (IP_ADAPTER_ADDRESSES*)buf.data(), &size);
  }
  if (r != NO_ERROR) return out;
  for (auto* a = (IP_ADAPTER_ADDRESSES*)buf.data(); a; a = a->Next) {
    if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
    const bool card = a->IfType == IF_TYPE_ETHERNET_CSMACD || a->IfType == IF_TYPE_IEEE80211;
    const bool router = a->FirstGatewayAddress != nullptr;
    const int rank = (router ? 0 : 2) + (card ? 0 : 1);
    for (auto* u = a->FirstUnicastAddress; u; u = u->Next) {
      if (!u->Address.lpSockaddr || u->Address.lpSockaddr->sa_family != AF_INET) continue;
      const uint8_t* ip = (const uint8_t*)&((sockaddr_in*)u->Address.lpSockaddr)->sin_addr;
      uint8_t mask[4] = {};
      const unsigned len = u->OnLinkPrefixLength > 32 ? 32 : u->OnLinkPrefixLength;
      for (unsigned i = 0; i < len; i++) mask[i / 8] |= (uint8_t)(0x80 >> (i % 8));
      add(out, ip, mask, rank);
    }
  }
#else
  ifaddrs* list = nullptr;
  if (getifaddrs(&list) != 0) return out;
  for (ifaddrs* i = list; i; i = i->ifa_next) {
    if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
    const uint8_t* ip = (const uint8_t*)&((sockaddr_in*)i->ifa_addr)->sin_addr;
    const uint8_t* mask = i->ifa_netmask ? (const uint8_t*)&((sockaddr_in*)i->ifa_netmask)->sin_addr : nullptr;
    add(out, ip, mask);
  }
  freeifaddrs(list);
#endif
  auto key = [](const LocalAddress& a) { return a.rank * 4 + (a.privateRange ? (a.ip.ip[0] == 192 ? 0 : 1) : 2); };
  std::stable_sort(out.begin(), out.end(), [&](const LocalAddress& x, const LocalAddress& y) { return key(x) < key(y); });
  return out;
}

std::string addressesText(uint16_t port) {
  std::string t;
  int n = 0;
  for (const LocalAddress& a : localAddresses()) {
    if (n == (port != 0 && port != kBasePort ? 1 : 2)) break;
    char b[40];
    if (port != 0 && port != kBasePort)
      std::snprintf(b, sizeof b, "%u.%u.%u.%u:%u", a.ip.ip[0], a.ip.ip[1], a.ip.ip[2], a.ip.ip[3], (unsigned)port);
    else
      std::snprintf(b, sizeof b, "%u.%u.%u.%u", a.ip.ip[0], a.ip.ip[1], a.ip.ip[2], a.ip.ip[3]);
    t += (n++ ? ", " : "") + std::string(b);
  }
  return t;
}

bool parseTyped(const std::string& typed, std::vector<Endpoint>& out) {
  std::string s;
  for (char c : typed)
    if (c != ' ') s += c;
  unsigned a[4], port = 0;
  char tail = 0;
  int n = std::sscanf(s.c_str(), "%u.%u.%u.%u:%u%c", &a[0], &a[1], &a[2], &a[3], &port, &tail);
  if (n < 4 || n == 6) return false;
  if (n == 4) {
    char b[32];
    std::snprintf(b, sizeof b, "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
    if (s != b) return false;
  }
  for (unsigned v : a)
    if (v > 255) return false;
  if (n == 5 && (port == 0 || port > 65535)) return false;
  out.clear();
  for (int i = 0; i < (n == 5 ? 1 : kPorts); i++) {
    Endpoint e = Endpoint::v4((uint8_t)a[0], (uint8_t)a[1], (uint8_t)a[2], (uint8_t)a[3], (uint16_t)(n == 5 ? port : kBasePort + i));
    out.push_back(e);
  }
  return true;
}

std::vector<uint8_t> makeBeacon(uint16_t version, const uint8_t tag[8], const uint8_t id[8]) {
  std::vector<uint8_t> b(kBeaconSize);
  b[0] = 0xB7;
  std::memcpy(&b[1], "XDLAN", 5);
  b[6] = 1;
  b[7] = (uint8_t)(version >> 8);
  b[8] = (uint8_t)version;
  std::memcpy(&b[9], tag, 8);
  std::memcpy(&b[17], id, 8);
  return b;
}

bool parseBeacon(const uint8_t* d, size_t n, uint16_t& version, uint8_t tag[8], uint8_t id[8]) {
  if (n != kBeaconSize || d[0] != 0xB7 || std::memcmp(d + 1, "XDLAN", 5) != 0 || d[6] != 1) return false;
  version = (uint16_t)(d[7] << 8 | d[8]);
  std::memcpy(tag, d + 9, 8);
  std::memcpy(id, d + 17, 8);
  return true;
}

}
