#include "xd_gba_page.h"

#include <gc_memcard.h>
#include <gen3_save.h>
#include <xd_gba.h>
#include <xd_gba_disc.h>
#include <xd_legality.h>
#include <xd_legality_disc.h>
#include <xd_playthrough_files.h>
#include <xd_save.h>
#include <xd_user_folder.h>

#include <array>
#include <cctype>
#include <map>
#include <playthrough.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#ifndef _WIN32
#define localtime_s(tmOut, timeIn) localtime_r((timeIn), (tmOut))
#endif

namespace xd::gbapage {

namespace fs = std::filesystem;
namespace mc = engine::memcard;
namespace g3 = engine::gen3;
using launcher::GameInfo;

namespace {

std::string Utf8(const fs::path& p) {
  const std::u8string u = p.u8string();
  return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

struct Rules {
  std::string disc;
  xd::gba::DiscRules trade;
  xd::legality::DiscRules legal;
};

std::mutex sMutex;
std::shared_ptr<Rules> sRules;

struct PlainRules {
  std::string disc;
  xd::gba::DiscRules trade;
  xd::legality::DiscRules legal;
};
std::shared_ptr<PlainRules> sPlain;

std::shared_ptr<PlainRules> PlainFor(std::string& why) {
  std::ifstream in(xd::SettingsFolder() / L"plain_game_disc.txt", std::ios::binary);
  std::string disc;
  std::getline(in, disc);
  while (!disc.empty() && (disc.back() == '\r' || disc.back() == '\n' || disc.back() == ' ')) disc.pop_back();
  const std::lock_guard<std::mutex> lock(sMutex);
  if (disc.empty()) {
    why = "no plain disc known";
    return nullptr;
  }
  if (sPlain && sPlain->disc == disc) return sPlain;
  auto p = std::make_shared<PlainRules>();
  p->disc = disc;
  if (!p->trade.Load(disc, why) || !xd::legality::LoadRulesFromDisc(disc, p->legal, why)) return nullptr;
  if (p->trade.SpeciesValid(253) || !p->trade.SpeciesValid(48)) {
    why = "the remembered disc is not the plain game";
    return nullptr;
  }
  sPlain = p;
  return sPlain;
}

constexpr struct {
  const char* slug;
  uint16_t row;
} kRestored[] = {{"venonat", 48}, {"hypno", 97}, {"furret", 162}, {"hoppip", 187}};

class RestoredRules : public xd::gba::GameRules {
public:
  RestoredRules(const xd::gba::GameRules& base, std::shared_ptr<PlainRules> plain, std::map<uint16_t, uint16_t> toXd)
      : base_(base), plain_(std::move(plain)), toXd_(std::move(toXd)) {
    for (const auto& [gba, xd] : toXd_) fromXd_[xd] = gba;
  }
  bool Restored(uint16_t xdSpecies, uint16_t* row = nullptr) const {
    const auto it = fromXd_.find(xdSpecies);
    if (it != fromXd_.end() && row != nullptr) *row = it->second;
    return it != fromXd_.end();
  }
  bool HasPlain() const { return plain_ != nullptr; }
  const PlainRules* Plain() const { return plain_.get(); }
  bool SpeciesValid(uint16_t s) const override {
    uint16_t r = 0;
    return Restored(s, &r) ? plain_ && plain_->trade.SpeciesValid(r) : base_.SpeciesValid(s);
  }
  uint8_t SecondAbility(uint16_t s) const override {
    uint16_t r = 0;
    return Restored(s, &r) ? (plain_ ? plain_->trade.SecondAbility(r) : 0) : base_.SecondAbility(s);
  }
  uint8_t GrowthGroup(uint16_t s) const override {
    uint16_t r = 0;
    return Restored(s, &r) ? (plain_ ? plain_->trade.GrowthGroup(r) : 0) : base_.GrowthGroup(s);
  }
  std::array<uint16_t, 6> BaseStats(uint16_t s) const override {
    uint16_t r = 0;
    return Restored(s, &r) ? (plain_ ? plain_->trade.BaseStats(r) : std::array<uint16_t, 6>{}) : base_.BaseStats(s);
  }
  uint16_t NationalDex(uint16_t s) const override {
    uint16_t r = 0;
    return Restored(s, &r) ? (plain_ ? plain_->trade.NationalDex(r) : 0) : base_.NationalDex(s);
  }
  uint16_t TradeEvolution(uint16_t s, uint16_t item) const override { return Restored(s) ? 0 : base_.TradeEvolution(s, item); }
  bool GrowthKnown(uint8_t g) const override { return base_.GrowthKnown(g); }
  uint32_t ExpForLevel(uint8_t g, uint8_t level) const override { return base_.ExpForLevel(g, level); }
  bool NatureRate(uint8_t n, int stat, uint8_t& mul, uint8_t& div) const override { return base_.NatureRate(n, stat, mul, div); }
  uint8_t MovePP(uint16_t m) const override { return base_.MovePP(m); }
  bool ItemKnown(uint16_t i) const override { return base_.ItemKnown(i); }
  bool ItemImportant(uint16_t i) const override { return base_.ItemImportant(i); }
  bool ItemHasName(uint16_t i) const override { return base_.ItemHasName(i); }
  uint16_t ItemHoldEffect(uint16_t i) const override { return base_.ItemHoldEffect(i); }
  const std::array<uint16_t, 256>& GbaCharsJapanese() const override { return base_.GbaCharsJapanese(); }
  const std::array<uint16_t, 256>& GbaCharsWestern() const override { return base_.GbaCharsWestern(); }
  uint16_t SpeciesFromGba(uint16_t g) const override {
    const auto it = toXd_.find(g);
    return it != toXd_.end() ? it->second : g;
  }
  uint16_t SpeciesToGba(uint16_t x) const override {
    const auto it = fromXd_.find(x);
    return it != fromXd_.end() ? it->second : x;
  }

private:
  const xd::gba::GameRules& base_;
  std::shared_ptr<PlainRules> plain_;
  std::map<uint16_t, uint16_t> toXd_, fromXd_;
};

constexpr const char* kNeedPlainDisc =
    "This XG save has Venonat, Hypno, Furret or Hoppip. Choose your plain Pokemon XD disc on the launcher's Disc page so the game can load them.";

struct View {
  std::shared_ptr<Rules> base;
  std::unique_ptr<RestoredRules> restored;
  xd::legality::Rules legal;
  const xd::gba::GameRules& Trade() const { return restored ? static_cast<const xd::gba::GameRules&>(*restored) : base->trade; }
  const xd::legality::Rules& Legal() const { return restored ? legal : base->legal.rules; }
  std::string Name(uint16_t s) const {
    std::string n = base->trade.Names().Species(s);
    uint16_t row = 0;
    if (n.empty() && restored && restored->Restored(s, &row) && restored->Plain() != nullptr) n = restored->Plain()->trade.Names().Species(row);
    return n;
  }
};

void FindRestored(const fs::path& cardRoot, const std::vector<uint8_t>& saveFile, View& v) {
  const xd::playthrough::SaveId id = xd::playthrough::SaveIdOf(saveFile);
  if (!id.found) return;
  engine::playthrough::Setup setup;
  std::string error;
  if (!engine::playthrough::ReadFile(cardRoot / "playthroughs" / "Card A" / (id.key + ".json"), setup, error)) return;
  std::map<uint16_t, uint16_t> toXd;
  for (const auto& r : setup.addedRows) {
    if (r.mod != "xg_restore" || r.table != "pokemon_data") continue;
    const std::string slug = r.label.empty() ? r.name : r.label.substr(r.label.find_last_of('/') + 1);
    std::string low;
    for (char c : slug)
      if (std::isalpha(static_cast<unsigned char>(c))) low += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const auto& k : kRestored)
      if (low == k.slug || low == std::string(k.slug) + "xd") toXd[k.row] = static_cast<uint16_t>(r.id);
  }
  if (toXd.empty()) return;
  std::string why;
  const std::shared_ptr<PlainRules> plain = PlainFor(why);
  v.restored = std::make_unique<RestoredRules>(v.base->trade, plain, toXd);
  v.legal = v.base->legal.rules;
  if (plain) {
    for (const auto& [row, xdNumber] : toXd) {
      if (row >= plain->legal.rules.species.size()) continue;
      if (v.legal.species.size() <= xdNumber) v.legal.species.resize(xdNumber + 1u);
      v.legal.species[xdNumber] = plain->legal.rules.species[row];
    }
  }
}

std::shared_ptr<Rules> RulesFor(const std::string& disc, std::string& error) {
  const std::lock_guard<std::mutex> lock(sMutex);
  if (sRules && sRules->disc == disc) return sRules;
  if (disc.empty()) {
    error = "Choose your Pokemon XD disc on the Disc page first: the trade takes its rules and names from it.";
    return nullptr;
  }
  auto r = std::make_shared<Rules>();
  r->disc = disc;
  if (!r->trade.Load(disc, error)) {
    error = "The disc can't be read: " + error;
    return nullptr;
  }
  if (!xd::legality::LoadRulesFromDisc(disc, r->legal, error)) {
    error = "The disc's rules can't be read: " + error;
    return nullptr;
  }
  sRules = r;
  return sRules;
}

bool ReadBytes(const fs::path& p, std::vector<uint8_t>& out) {
  std::ifstream in(p, std::ios::binary);
  if (!in) return false;
  out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  return true;
}

bool WriteBytes(const fs::path& p, const std::vector<uint8_t>& bytes) {
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  out.close();
  return static_cast<bool>(out);
}

struct XdSide {
  fs::path file;
  mc::CardFile card;
  xd::save::Save save;
  xd::save::ReadReport report;
  std::vector<uint8_t> data;
};

bool LoadXd(const fs::path& cardRoot, XdSide& out, std::string& error) {
  std::error_code ec;
  const fs::path folder = cardRoot / "USA" / "Card A";
  for (const auto& e : fs::directory_iterator(folder, ec)) {
    std::vector<uint8_t> bytes;
    mc::CardFile card;
    std::string why;
    if (!e.is_regular_file(ec) || !ReadBytes(e.path(), bytes) || !mc::ReadGci(bytes, card, why)) continue;
    if (card.entry.fileName != "PokemonXD" || card.entry.gameCode != "GXXE") continue;
    if (card.data.size() < xd::save::kFileSize) continue;
    out.file = e.path();
    out.card = std::move(card);
    out.data.assign(out.card.data.begin(), out.card.data.begin() + static_cast<std::ptrdiff_t>(xd::save::kFileSize));
    if (!xd::save::ReadSave(out.data, out.save, out.report, why)) {
      error = "The Pokemon XD save can't be read: " + why;
      return false;
    }
    return true;
  }
  error = "This save is empty: there is no Pokemon XD save to trade from yet. Play and save once first.";
  return false;
}

bool LoadGba(const fs::path& file, g3::Save& out, std::string& error, std::vector<std::string>* notes = nullptr) {
  std::vector<uint8_t> bytes;
  if (!ReadBytes(file, bytes)) {
    error = "The file can't be read: " + Utf8(file);
    return false;
  }
  if (bytes.size() < g3::kFlashSize || bytes.size() > g3::kFlashSize + 0x100) {
    error = "This is not a Game Boy Advance Pokemon save (those are 128 KB; this file is " +
            std::to_string(bytes.size() / 1024) + " KB).";
    return false;
  }
  std::vector<std::string> warnings;
  if (!g3::ReadSave(bytes, g3::Game::Unknown, out, error, warnings)) {
    return false;
  }
  if (notes != nullptr) {
    for (const std::string& w : warnings) {
      std::string line = "About the GBA save: " + w;
      if (line.back() != '.') line += '.';
      notes->push_back(line);
    }
  }
  return true;
}

xd::save::Pokemon AsPokemon(const xd::gba::XdMon& m) { return xd::save::ParsePokemon(m.raw.data(), m.order); }

std::string Problem(const View& v, const xd::gba::XdMon& mon, xd::gba::State state, bool fromXd,
                    const xd::save::Save* xdSave) {
  using xd::gba::State;
  const bool restored = v.restored && v.restored->Restored(mon.Species());
  if (restored && !v.restored->HasPlain()) return kNeedPlainDisc;
  if (state == State::Empty && !fromXd && mon.Species() != 0 && !v.Trade().SpeciesValid(mon.Species())) {
    for (const auto& k : kRestored) {
      if (mon.Species() == k.row) {
        return "XG took this Pokemon out. It can come to an XG save once your plain Pokemon XD disc is chosen on the launcher's Disc page "
               "and the XG game has been played and saved with it since.";
      }
    }
  }
  if (state == State::Empty) return "empty";
  if (state != State::Tradeable) return xd::gba::StateText(state);
  xd::gba::XdMon arriving = mon;
  if (!fromXd) xd::gba::ResetStats(arriving, v.Trade());
  const xd::save::Pokemon p = AsPokemon(arriving);
  if (fromXd) {
    if ((p.species > 411 && !restored) || v.Trade().NationalDex(p.species) > 386 || v.Trade().NationalDex(p.species) == 0) {
      return "A Generation 4 Pokemon can't go into a Game Boy Advance game: they don't have it.";
    }
  }
  xd::legality::Context ctx;
  ctx.movesNotJudged = !fromXd || restored;
  if (fromXd && xdSave != nullptr) ctx.shadow = xdSave->ShadowOf(p);
  const auto res = xd::legality::Check(p, v.Legal(), xd::legality::Level::Legal, ctx);
  if (!res.Ok()) return "Not possible in the game: " + res.Text(" ");
  return "";
}

GameInfo::Saves::TradeMon RowOf(const View& v, const xd::gba::XdMon& m, const std::string& problem) {
  GameInfo::Saves::TradeMon row;
  const auto& n = v.base->trade.Names();
  std::string s = v.Name(m.Species());
  row.species = s.empty() ? "Pokemon #" + std::to_string(m.Species()) : s;
  row.nickname = xd::save::ToUtf8(m.Text(0x4E));
  row.level = std::to_string(m.Level());
  row.item = m.Item() == 0 ? "-" : (n.Item(m.Item()).empty() ? "item #" + std::to_string(m.Item()) : n.Item(m.Item()));
  row.problem = problem;
  return row;
}

std::string Stamp() {
  std::time_t t = std::time(nullptr);
  std::tm tm{};
  localtime_s(&tm, &t);
  char buf[32];
  std::strftime(buf, sizeof(buf), "%Y-%m-%d_%H-%M-%S", &tm);
  return buf;
}

}

bool Open(const fs::path& cardRoot, const fs::path& gbaFile, const std::string& discPath, GameInfo::Saves::TradeView& out,
          std::string& error) {
  const auto rules = RulesFor(discPath, error);
  if (!rules) return false;
  XdSide xd;
  if (!LoadXd(cardRoot, xd, error)) return false;
  g3::Save gba;
  std::vector<std::string> gbaNotes;
  if (!LoadGba(gbaFile, gba, error, &gbaNotes)) return false;
  View v;
  v.base = rules;
  FindRestored(cardRoot, xd.data, v);
  const xd::gba::PartyView xp = xd::gba::XdParty(xd.save, v.Trade());
  const xd::gba::PartyView gp = xd::gba::GbaParty(gba, v.Trade(), xd.save.order);
  out = GameInfo::Saves::TradeView{};
  out.notes = gbaNotes;
  out.mineWho = xd::save::ToUtf8(xd.save.trainerName);
  out.theirsWho = std::string(g3::GameName(gba.game)) + " save";
  for (int i = 0; i < 6; i++) {
    out.mine.push_back(RowOf(v, xp.mons[static_cast<size_t>(i)],
                             Problem(v, xp.mons[static_cast<size_t>(i)], xp.states[static_cast<size_t>(i)], true, &xd.save)));
    if (i < gba.PartyCount()) {
      out.theirs.push_back(RowOf(v, gp.mons[static_cast<size_t>(i)],
                                 Problem(v, gp.mons[static_cast<size_t>(i)], gp.states[static_cast<size_t>(i)], false, nullptr)));
    }
  }
  out.notes.push_back("The trade is one for one between the two parties, as the GameCube's link-cable trade is. Pokemon in a "
                      "GBA game's PC boxes have to be moved into its party first.");
  out.notes.push_back("Your GBA save is never changed: the trade makes a new file next to it (<name>.traded.sav). Put it in "
                      "place of the original while the GBA game or emulator is closed.");
  return true;
}

GameInfo::Saves::TradeResult Trade(const fs::path& cardRoot, const fs::path& gbaFile, const std::string& discPath, int xdSlot,
                            int gbaSlot) {
  GameInfo::Saves::TradeResult result;
  auto fail = [&](const std::string& why) {
    result.ok = false;
    result.message = "No trade: " + why + " Nothing was written.";
    return result;
  };
  std::string error;
  const auto rules = RulesFor(discPath, error);
  if (!rules) return fail(error);
  XdSide xd;
  if (!LoadXd(cardRoot, xd, error)) return fail(error);
  g3::Save gba;
  if (!LoadGba(gbaFile, gba, error)) return fail(error);
  if (xdSlot < 0 || xdSlot > 5 || gbaSlot < 0 || gbaSlot > 5) return fail("Choose one Pokemon on each side.");
  View v;
  v.base = rules;
  FindRestored(cardRoot, xd.data, v);
  const xd::gba::PartyView xp = xd::gba::XdParty(xd.save, v.Trade());
  const xd::gba::PartyView gp = xd::gba::GbaParty(gba, v.Trade(), xd.save.order);
  if (const std::string why = Problem(v, xp.mons[static_cast<size_t>(xdSlot)], xp.states[static_cast<size_t>(xdSlot)], true, &xd.save); !why.empty()) {
    return fail("your Pokemon can't go: " + why);
  }
  if (gbaSlot >= gba.PartyCount()) return fail("There is no Pokemon in that place of the GBA party.");
  if (const std::string why = Problem(v, gp.mons[static_cast<size_t>(gbaSlot)], gp.states[static_cast<size_t>(gbaSlot)], false, nullptr); !why.empty()) {
    return fail("the GBA Pokemon can't come: " + why);
  }
  xd::gba::TradeRequest req;
  req.xdSlot = xdSlot;
  req.gbaSlot = gbaSlot;
  xd::gba::TradeResult r = xd::gba::Trade(xd.data, xd.save, xd.report, gba, req, v.Trade());
  if (!r.ok) return fail(r.error + ".");

  {
    xd::save::Save check;
    xd::save::ReadReport rep;
    std::string err;
    if (!xd::save::ReadSave(r.xdFile, check, rep, err) || check.slot == xd.save.slot || check.saveCount <= xd.save.saveCount) {
      return fail("the new XD save did not pass the program's own check (" + err + ").");
    }
    const xd::gba::PartyView np = xd::gba::XdParty(check, v.Trade());
    if (np.mons[static_cast<size_t>(xdSlot)].Pid() != gp.mons[static_cast<size_t>(gbaSlot)].Pid()) {
      return fail("the new XD save does not hold the Pokemon that should arrive.");
    }
    g3::Save gcheck;
    std::vector<std::string> warnings;
    if (!g3::ReadSave(r.gbaFile, gba.game, gcheck, err, warnings) || gcheck.counter != gba.counter + 1) {
      return fail("the new GBA save did not pass the program's own check (" + err + ").");
    }
    const g3::PlainMon got = gcheck.PartyMon(gbaSlot);
    if (!got.checksumOk || got.Pid() != xp.mons[static_cast<size_t>(xdSlot)].Pid()) {
      return fail("the new GBA save does not hold the Pokemon that should arrive.");
    }
  }

  const fs::path backup = cardRoot / "save_backups" / ("gba_trade_" + Stamp());
  std::error_code ec;
  fs::create_directories(backup, ec);
  if (ec || !fs::copy_file(xd.file, backup / xd.file.filename(), ec) || !fs::copy_file(gbaFile, backup / gbaFile.filename(), ec)) {
    return fail("the backup copies could not be made in " + Utf8(backup) + " (" + ec.message() + ").");
  }
  mc::CardFile out = xd.card;
  std::memcpy(out.data.data(), r.xdFile.data(), xd::save::kFileSize);
  fs::path tmp = xd.file;
  tmp += ".trade.tmp";
  fs::path gbaName = gbaFile.stem();
  gbaName += ".traded";
  gbaName += gbaFile.extension();
  const fs::path gbaOut = gbaFile.parent_path() / gbaName;
  if (!WriteBytes(gbaOut, r.gbaFile)) return fail("the new GBA save could not be written to " + Utf8(gbaOut) + ".");
  if (!WriteBytes(tmp, mc::MakeGci(out))) {
    fs::remove(tmp, ec);
    return fail("the new XD save could not be written.");
  }
  fs::rename(tmp, xd.file, ec);
  if (ec) {
    fs::remove(tmp, ec);
    return fail("the XD save could not be replaced.");
  }
  xd::playthrough::KeepExtensionPaired(std::vector<uint8_t>(xd.card.data.begin(), xd.card.data.begin() + static_cast<std::ptrdiff_t>(xd::save::kFileSize)), r.xdFile);
  auto nameOf = [&](uint16_t s) { return v.Name(s).empty() ? "#" + std::to_string(s) : v.Name(s); };
  result.ok = true;
  result.message = "Traded: " + nameOf(xp.mons[static_cast<size_t>(xdSlot)].Species()) + " (XD party #" + std::to_string(xdSlot + 1) +
                   ") <-> " + nameOf(gp.mons[static_cast<size_t>(gbaSlot)].Species()) + " (GBA party #" + std::to_string(gbaSlot + 1) +
                   "). The XD save now holds the new Pokemon. The new GBA save is " + Utf8(gbaOut) +
                   " (your original is unchanged). Backups of both: " + Utf8(backup) + ".";
  return result;
}

}
