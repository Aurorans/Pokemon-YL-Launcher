#ifndef XD_FIELD_POKEMON_H
#define XD_FIELD_POKEMON_H

namespace xd::fieldmon {

inline constexpr int kSlots = 8;

int Show(int slot, int species, float x, float y, float z, float angle, bool moving, float height, bool shiny = false, bool running = false,
         float speed = 0.6f);
void Hide(int slot);
void Clear();
bool InView(float x, float y, float z, float marginDegrees);

}

#endif
