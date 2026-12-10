#ifndef ENGINE_ROOM_SHAPE_H
#define ENGINE_ROOM_SHAPE_H

#include "room_ccd.h"
#include "room_hsd.h"
#include "room_recipe.h"

#include <functional>
#include <string>
#include <vector>

namespace engine::rooms {

struct ShapeSource { const HsdArchive* arc = nullptr; const SceneInfo* scene = nullptr; };

struct SurfaceInfo {
  int model = 0, joint = 0, mesh = 0;
  int triangles = 0;
  bool normals = false, colors = false, texture = false, usable = true;
  std::string why;
  float uv[4] = {}, size[2] = {}, color[4] = {};
  uint32_t renderMode = 0;
  int textureWidth = 0, textureHeight = 0;
};
bool ShapeListSurfaces(const HsdArchive& a, const SceneInfo& scene, std::vector<SurfaceInfo>& out);

bool BuildShape(const RecipeShape& s, HsdArchive& map, const SceneInfo& baseScene, Ccd& ccd, const std::function<ShapeSource(const std::string&)>& source,
                std::vector<std::string>& report, std::vector<std::string>& problems, HsdPieceCache* cache, uint32_t* bytesAdded = nullptr,
                std::vector<std::vector<uint16_t>>* doorExitIds = nullptr);
bool BuildSolids(const RecipeSolids& so, HsdArchive& map, const std::function<ShapeSource(const std::string&)>& source, std::vector<std::string>& report,
                 std::vector<std::string>& problems, HsdPieceCache* cache, uint32_t* bytesAdded = nullptr);

}

#endif
