#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "net_types.h"

namespace xdnet::lan {

constexpr uint16_t kBasePort = 48650;
constexpr int kPorts = 4;
constexpr uint32_t kBeaconIntervalMs = 1000;
constexpr size_t kBeaconSize = 25;

struct LocalAddress {
  Endpoint ip;
  Endpoint broadcast;
  bool privateRange = false;
  int rank = 0;
};
std::vector<LocalAddress> localAddresses();
std::string addressesText(uint16_t port);
bool parseTyped(const std::string& typed, std::vector<Endpoint>& out);

std::vector<uint8_t> makeBeacon(uint16_t version, const uint8_t tag[8], const uint8_t id[8]);
bool parseBeacon(const uint8_t* d, size_t n, uint16_t& version, uint8_t tag[8], uint8_t id[8]);
inline bool looksLikeBeacon(const uint8_t* d, size_t n) { return n == kBeaconSize && d[0] == 0xB7; }

}
