#ifndef ENGINE_ROOM_RECIPE_H
#define ENGINE_ROOM_RECIPE_H

#include "room_ccd.h"
#include "room_hsd.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace engine::rooms {

constexpr int kRecipeVersion = 1;

struct RecipeHide { int model = 0, joint = 0; bool children = true; };
struct RecipeMove {
  int model = 0, joint = 0;
  float by[3] = {}, turn = 0;
  int record = -1;
  bool hasArea = false;
  float area[4] = {};
};
struct RecipePiece {
  std::string from;
  int model = 0, joint = 0;
  float at[3] = {}, turn = 0;
  std::string hash;
  std::string collide = "none";
  float height = 0;
  std::string gltf;
  float scale = 1;
  bool mirror = false;
  std::vector<std::pair<std::string, std::array<float, 2>>> scroll;
};
struct RecipePatch {
  std::string from, hash;
  int model = 0, joint = 0;
  int region = 0;
  float area[4] = {}, circle[3] = {};
  std::vector<std::array<float, 2>> outline;
  std::vector<std::array<float, 3>> at;
  float spacing = 8, jitter = 0.35f, y = 0, scale = 1, scaleJitter = 0, turn = 0;
  bool randomTurn = true, turnGiven = false;
  bool mirror = false;
  int seed = 1, max = 600;
};
std::vector<std::array<float, 4>> PatchPlaces(const RecipePatch& p);
struct RecipeWall { float x0 = 0, z0 = 0, x1 = 0, z1 = 0, y = -2.f, height = 24.f; bool flip = false; };
struct RecipeBox { float cx = 0, cz = 0, hx = 5, hz = 5, y = -2.f, height = 24.f; };
struct RecipeArea { float x0 = 0, z0 = 0, x1 = 0, z1 = 0; };
struct RecipeEntrance { float x = 0, y = 0, z = 0, angle = 0; std::string exitOf; };
struct RecipeCamera {
  int kind = 0;
  float pos[3] = {}, distance = 60, height = 40, rotY = 0, radius = 80, ratio = 1, angle = 0, powValue = 1, blendTime = 30, fov = 30;
};

struct ShapeSurface {
  std::string name;
  std::string from;
  int model = 0, joint = 0, mesh = 0;
  bool hasUv = false, hasSize = false, hasColor = false;
  float uv[4] = {0, 0, 1, 1};
  float size[2] = {10, 10};
  float color[4] = {128, 128, 128, 255};
  bool opaque = false;
  bool turn = false;
  std::string hash;
};
struct ShapeBand { std::string surface; float to = 0; };
struct ShapeDoor {
  float at[2] = {}; float width = 14;
  int exit = -1;
  float step = 0;
  std::string stepSurface;
  std::string to;
  int toEntrance = 0;
};
struct ShapeArea {
  float x0 = 0, z0 = 0, x1 = 0, z1 = 0; std::string surface; bool inlay = false, circle = false; float cx = 0, cz = 0, r = 0;
  bool hasY = false; float y = 0;
};
struct ShapeExtraWall {
  float line[4] = {};
  bool hasY = false, hasThickness = false, hasBands = false, hasTop = false, hasOutside = false, hasEnds = false;
  float y = 0, height = 20, thickness = 2;
  std::vector<ShapeBand> bands;
  std::string top, outside, ends;
  bool flip = false, collide = true;
};
struct RecipeSolids {
  bool given = false;
  std::vector<ShapeSurface> surfaces;
  struct Face {
    std::string surface;
    std::vector<std::array<float, 3>> points;
    float u[3] = {};
    bool hasU = false;
    float shade = 1;
  };
  std::vector<Face> faces;
};
struct RecipeShape {
  bool given = false;
  std::vector<ShapeSurface> surfaces;
  std::vector<std::array<float, 2>> outline;
  std::string floorSurface;
  float floorY = 0;
  float edgeShade = 0.75f, edgeShadeWidth = 8;
  float floorGrid = 4;
  float wallHeight = 20, frontHeight = -1, thickness = 2;
  std::vector<ShapeBand> bands;
  std::string topSurface, outsideSurface;
  std::string endsSurface;
  std::vector<ShapeExtraWall> extraWalls;
  std::vector<ShapeDoor> doors;
  std::vector<ShapeArea> ground;
  std::vector<int> keepModels;
};
struct RecipeEffect {
  std::string bank;
  std::string file;
  int id = 0;
  float at[3] = {}, turn = 0;
  bool loop = true;
};

struct RoomRecipe {
  int version = 0;
  RecipeShape shape;
  RecipeSolids solids;
  std::vector<ShapeDoor> exits;
  std::string name, base, baseHash;
  std::vector<RecipeHide> hide;
  std::vector<RecipeMove> move;
  std::vector<RecipePiece> pieces;
  std::vector<RecipePatch> patches;
  std::vector<RecipeWall> wallsAdd;
  std::vector<RecipeBox> boxes;
  std::vector<RecipeArea> wallsRemove;
  bool entrancesGiven = false, cameraGiven = false;
  struct BaseTransform {
    bool given = false, mirror = false;
    float scale = 1, turn = 0, at[3] = {};
  } baseTransform;
  std::vector<RecipeEntrance> entrances;
  std::vector<RecipeCamera> camera;
  struct WorldMap {
    bool given = false;
    std::string like, name, text, picture = "like";
    float offset[3] = {};
    int flag = 0;
    std::string flagName;
    std::string markerLike, markerModel;
    float markerScale = 1.f;
    int markerColor[3] = {255, 255, 255};
    float pictureEye[3] = {0.f, 40.f, 80.f}, pictureAt[3] = {0.f, 10.f, 0.f};
    float pictureFov = 50.f;
  } worldMap;
  std::vector<RecipeEffect> effects;
};

bool ParseRecipe(const std::string& json, RoomRecipe& out, std::vector<std::string>& problems);
std::string RecipeToJson(const RoomRecipe& r);

std::vector<uint8_t> EntranceBytes(const std::vector<RecipeEntrance>& e);
std::vector<uint8_t> CameraBytes(const std::vector<RecipeCamera>& c);

struct RoomInputs {
  std::vector<uint8_t> map, collision;
  std::function<bool(const std::string& archive, std::vector<uint8_t>& map)> sourceMap;
  std::function<std::string(const std::vector<uint8_t>&)> hashOf;
  std::function<bool(const std::string& path, std::vector<uint8_t>& bytes)> readPart;
  using NamedFile = std::pair<std::string, std::vector<uint8_t>>;
  std::function<bool(const std::string& archive, std::vector<NamedFile>& files)> particleFiles;
  std::vector<NamedFile> baseParticleFiles;
  uint32_t maxArchiveBytes = 0;
  uint32_t baseArchiveBytes = 0;
};

struct RoomOutputs {
  std::vector<uint8_t> map, collision;
  std::vector<std::string> report;
  uint32_t mapBytes = 0, collisionBytes = 0, textureBytesAdded = 0;
  int pieces = 0;
  std::vector<std::vector<uint16_t>> doorExitIds;
  std::vector<uint8_t> markerArchive;
  std::vector<uint8_t> particleBank;
  std::string particleBankName;
  int effects = 0;
};

std::string RoomSha1(const uint8_t* data, size_t size);

bool ApplyRecipe(const RoomRecipe& r, const RoomInputs& in, RoomOutputs& out, std::vector<std::string>& problems);

}

#endif
