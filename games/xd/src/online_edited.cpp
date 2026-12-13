#include "online_team.h"

#include "xd_playthrough_files.h"

#include <playthrough.h>
#include <saveext.h>

#include <filesystem>
#include <system_error>

namespace xd::online {

namespace fs = std::filesystem;

namespace {
bool SetupOfCardRoot(const fs::path& cardRoot, const std::vector<uint8_t>& saveFileData, engine::playthrough::Setup& setup) {
  const xd::playthrough::SaveId id = xd::playthrough::SaveIdOf(saveFileData);
  if (!id.found) return false;
  std::string error;
  const fs::path file = engine::playthrough::FileFor(cardRoot / L"playthroughs" / L"Card A", id.key);
  std::error_code ec;
  return fs::exists(file, ec) && engine::playthrough::ReadFile(file, setup, error);
}
fs::path CardRootAbove(const fs::path& savePath) {
  std::error_code ec;
  fs::path dir = savePath.parent_path();
  for (int up = 0; up < 5 && !dir.empty(); up++, dir = dir.parent_path()) {
    if (fs::is_directory(dir / L"playthroughs", ec)) return dir;
  }
  return {};
}
}

std::vector<std::string> EditorOrdersOfCardRoot(const fs::path& cardRoot, const std::vector<uint8_t>& saveFileData) {
  engine::playthrough::Setup setup;
  if (!SetupOfCardRoot(cardRoot, saveFileData, setup)) return {};
  return setup.editorShadows;
}

std::vector<std::string> EditorOrdersBesideSave(const fs::path& savePath, const std::vector<uint8_t>& saveFileData) {
  const fs::path root = CardRootAbove(savePath);
  return root.empty() ? std::vector<std::string>() : EditorOrdersOfCardRoot(root, saveFileData);
}

std::vector<std::string> GameOptionsOfCardRoot(const fs::path& cardRoot, const std::vector<uint8_t>& saveFileData) {
  engine::playthrough::Setup setup;
  if (!SetupOfCardRoot(cardRoot, saveFileData, setup)) return {};
  return setup.options;
}

std::vector<uint8_t> ShadowSectionBesideSave(const fs::path& savePath, const std::vector<uint8_t>& saveFileData) {
  const fs::path root = CardRootAbove(savePath);
  if (root.empty()) return {};
  const xd::playthrough::SaveId id = xd::playthrough::SaveIdOf(saveFileData);
  if (!id.found) return {};
  const engine::saveext::Loaded l = engine::saveext::Load(root / L"playthroughs" / L"Card A", id.key, engine::saveext::Hash64(saveFileData.data(), saveFileData.size()));
  if (l.state != engine::saveext::State::Paired) return {};
  const engine::saveext::Section* s = l.file.Find("shadow");
  return s != nullptr ? s->data : std::vector<uint8_t>();
}

}
