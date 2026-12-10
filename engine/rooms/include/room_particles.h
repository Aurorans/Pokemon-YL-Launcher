#ifndef ENGINE_ROOM_PARTICLES_H
#define ENGINE_ROOM_PARTICLES_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace engine::rooms {

struct ParticleGenerator {
  int id = 0;
  int genLife = 0;
  int life = 0;
  int texGroup = 0;
};
struct ParticleBankInfo {
  bool native = false;
  std::vector<ParticleGenerator> generators;
  const ParticleGenerator* Find(int id) const {
    for (const ParticleGenerator& g : generators) if (g.id == id) return &g;
    return nullptr;
  }
};

bool ParticleBankRead(const uint8_t* bytes, size_t size, ParticleBankInfo& out, std::string& why);

}

#endif
