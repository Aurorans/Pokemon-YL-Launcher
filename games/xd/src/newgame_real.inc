namespace nr {

namespace pw = xd::portwin;
using ::real::Add;
using ::real::Box;
using ::real::Piece;
using ::real::SetMsg;
using ::real::Show;
using ::real::Tint;
using ::real::TintRgb;
using ::real::kArrowsT;
using ::real::kCursorT;
constexpr int32_t kMenu = ::real::kMenu;
constexpr int32_t kOpt = 0x117;

enum Pg { kHome, kRules, kPokemon, kChallenges, kLooks, kExtras, kTabs, kSpeed = kTabs, kShiny, kRando, kRGroup, kNuz = kRGroup + 8, kCaps, kSources, kPins,
          kTimer, kMods, kSummary, kCode };
constexpr int kGroups = 8;

struct NR {
  std::string label, value, left, right;
  int set = -1;
  int to = -1;
  bool grey = false;
  std::string why;
  std::string desc;
  bool arrows = false;
  std::function<int(bool l, bool r, bool a)> act;
  std::vector<std::string> choices;
  int at = -1;
  std::function<void(int)> pick;
  bool start = false;
  bool alignRight = false;
  bool wide = false;
};

struct Where { int page = kHome, cursor = 0, first = 0; };
struct G {
  Where w;
  std::vector<Where> back;
  int tabCursor[kTabs] = {};
  int frames = 0, closing = 0;
  bool done = false;
  bool quit = false;
  std::string desc, why;
  int descPage = 0;
  uint32_t descFrames = 0;
  int preset = 0;
  std::string presetSig;
  State atOpen;
  bool summaryOnChange = false;
  std::string code;
  int codeCursor = 0;
  std::string codeMessage;
  int pinSource = 0;
  bool looksOnly = false;
} g;

constexpr int kRowsShown = 7, kTop = 97, kPitch = 33, kBarH = 32;

bool Enhanced() { return s.engine == engine::playthrough::Engine::Enhanced; }
const char* NeedsEnhanced() { return Tr("Needs Enhanced: choose it in \"How it plays\" (RULES)."); }
std::string OnOff(bool on) { return on ? Tr("On") : Tr("Off"); }
const auto& Schema() { return xd::randomizer::GetSchema(); }
uint32_t Sw(const char* id) { return s.rStyle == 0 ? 0 : CodeSettings(s.rCode).Get(Schema(), id); }
bool RuleOn(const char* id) { const int i = RuleIndex(id); return i >= 0 && s.rules[static_cast<size_t>(i)]; }

std::string Upper(std::string t) {
  for (char& c : t) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return t;
}

NR FromS(const SRow& r) {
  NR n;
  n.label = RowLabel(r);
  std::string l, rt, v;
  int set = -1;
  RowValues(r, l, rt, v, set);
  n.left = l, n.right = rt, n.value = v, n.set = set;
  n.desc = RowInfo(r);
  n.arrows = set < 0 && !v.empty();
  n.act = [r](bool left, bool right, bool a) {
    bool close = false;
    return ActRow(r, left, right, a, close);
  };
  return n;
}
NR GreyS(const SRow& r, const std::string& why) {
  NR n = FromS(r);
  n.grey = true, n.why = why, n.act = nullptr, n.arrows = false;
  return n;
}
NR RuleRow(int rule) {
  const auto& R = xd::challenges::Rules()[static_cast<size_t>(rule)];
  NR n = FromS({Kind::Challenges, nullptr, -1, rule});
  n.label = R.label();
  n.desc = R.info();
  if (const std::string why = RuleBlockedWhy(R.id); !why.empty()) n.grey = true, n.why = why, n.act = nullptr;
  else if (const xd::challenges::Rule* need = NeededOff(rule)) n.grey = true, n.why = Fmt(Tr("Turn \"%s\" on first."), need->label()), n.act = nullptr;
  return n;
}
NR Link(const std::string& label, const std::string& value, int to, const std::string& desc) {
  NR n;
  n.label = label, n.value = value, n.to = to, n.desc = desc;
  return n;
}

enum Preset { kClassic, kModern, kRandomRun, kNuzRun, kRandomNuz, kLastTime, kMyOwn, kPresets };
const char* PresetName(int p) {
  switch (p) {
  case kClassic: return Tr("Classic GameCube");
  case kModern: return Tr("Modern rules");
  case kRandomRun: return Tr("Randomizer run");
  case kNuzRun: return Tr("Nuzlocke run");
  case kRandomNuz: return Tr("Randomizer Nuzlocke");
  case kLastTime: return Tr("As last time");
  default: return Tr("My own");
  }
}
std::string PresetInfo(int p) {
  switch (p) {
  case kClassic: return Tr("Classic GameCube: the game exactly as on the GameCube (Faithful, no mods).");
  case kModern: return Tr("Modern rules: Enhanced with the newest battle rules this PC can have (Gen 7 with both packs, Gen 4 with the Gen 4 pack, else XD rules with the physical/special split and the Fairy type).");
  case kRandomRun: return Tr("Randomizer run: the randomizer on Classic with a new code: other Pokemon, trainers' teams, items and moves.");
  case kNuzRun: return Tr("Nuzlocke run: a fainted Pokemon is lost, one catch per area, and level caps.");
  case kRandomNuz: return Tr("Randomizer Nuzlocke: the randomizer on Classic and the Nuzlocke rules with level caps.");
  case kLastTime: return Tr("As last time: the setup you started your last New Game with.");
  default: return Tr("My own: what you set on the pages.");
  }
}
std::string ModernMissing() {
  if (!rp::Gen4Ready()) return rp::Gen4Why();
  if (!rp::Gen57Ready()) return rp::Gen57Why();
  return {};
}
void ApplyClassic() {
  s.engine = engine::playthrough::Engine::Faithful;
  for (xd::pt::ModChoice& m : s.defaults.mods) m.on = false;
  s.rStyle = 0;
  s.choice = engine::rulesets::Default(xd::rulesets::Registry());
  s.choice.looks.preset = "original_xd", s.choice.looks.sources = {"xd"};
  s.shinyOdds = 0, s.shinyUnlock = 0, s.starterChoose = 0, s.starterTwo = 0, s.expShare = 0, s.pcBoxes = 8;
  s.moreShadows = 0, s.moreShadowsPct = 0, s.moreShadowsNote.clear();
  s.rules.assign(s.rules.size(), false);
}
void ApplyPreset(int p, bool real) {
  const std::vector<xd::pt::ModChoice> mods = s.defaults.mods;
  const auto engineWas = s.engine;
  if (p == kLastTime) {
    const auto timer = std::vector<int>(s.timer, s.timer + 4);
    s = g.atOpen;
    for (int k = 0; k < 4; k++) s.timer[k] = timer[static_cast<size_t>(k)];
  } else if (p != kMyOwn) {
    ApplyClassic();
    if (p != kClassic) s.defaults.mods = mods;
    if (p == kModern) {
      s.engine = engine::playthrough::Engine::Enhanced;
      if (rp::Gen57Ready()) rp::SetGens(7), rp::SetRuleSet("gen7");
      else if (rp::Gen4Ready()) rp::SetGens(4), rp::SetRuleSet("gen4");
      else s.choice.mechanics[xd::rulesets::kSplit] = "on", s.choice.mechanics[xd::rulesets::kModernTypes] = "on";
    }
    if ((p == kRandomRun || p == kRandomNuz) && xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) {
      if (real) s.rCode.clear();
      SetRandomizerStyle(2);
    }
    if (p == kNuzRun || p == kRandomNuz) {
      for (const char* id : {"nuzlocke_faint", "nuzlocke_one_per_area", "level_cap"}) {
        const int i = RuleIndex(id);
        if (i >= 0 && RuleBlockedWhy(id).empty()) SetRule(i, true);
      }
    }
  }
  if (real && s.engine != engineWas) {
    const auto e = s.engine;
    s.engine = engineWas;
    SetEngine(e);
  } else if (real) {
    engine::playthrough::ApplyEngine(es::Global(), s.engine);
  }
}
std::string SigOf() { return engine::playthrough::Label(Chosen()) + "|" + std::to_string(s.timer[0]) + std::to_string(s.timer[1]) + std::to_string(s.timer[2]) + std::to_string(s.timer[3]); }
int PresetMatch() {
  const std::string now = SigOf();
  for (int p : {kClassic, kModern}) {
    const State keep = s;
    ApplyPreset(p, false);
    const bool same = SigOf() == now;
    s = keep;
    if (same) return p;
  }
  return -1;
}
std::string PresetShown() {
  if (g.preset == kMyOwn) return PresetName(kMyOwn);
  if (SigOf() != g.presetSig) return Fmt(Tr("%s (changed)"), PresetName(g.preset));
  return PresetName(g.preset);
}

std::string StarterShort() {
  if (!StarterBlockedWhy().empty()) return Tr("randomizer's starter");
  return s.starterChoose == 0 ? Tr("Eevee") : s.starterTwo != 0 ? Tr("Choose two") : Tr("Choose one");
}
std::string RulesLine() {
  std::string t = std::string(Enhanced() ? Tr("Enhanced") : Tr("Faithful")) + " - " + rp::RuleSetValue();
  return t;
}
std::string PokemonLine() { return rp::PokemonValue() + " - " + StarterShort(); }
std::string ChallengesLine() {
  std::vector<std::string> on;
  const bool faint = RuleOn("nuzlocke_faint"), area = RuleOn("nuzlocke_one_per_area");
  if (faint || area) on.push_back(faint && area ? Tr("Nuzlocke") : faint ? Tr("Fainted is lost") : Tr("One catch per area"));
  if (RuleOn("level_cap")) on.push_back(Tr("Level caps"));
  if (RuleOn("no_battle_items")) on.push_back(Tr("No items"));
  if (RuleOn(xd::xg::kMoveFixesRule)) on.push_back(Tr("XG move effects"));
  if (on.empty()) return Tr("None");
  std::string t;
  for (const std::string& x : on) t += (t.empty() ? "" : " - ") + x;
  return t;
}
std::string LooksLine() { return rp::LooksValue(); }
int ModsOn() {
  int n = 0;
  for (const auto& m : s.defaults.mods) n += m.on ? 1 : 0;
  return n;
}
std::string TimerLine() { return s.timer[0] == 0 ? std::string(Tr("No timer")) : std::string(Tr(xd::speedrun::RowName(0, s.timer[0]))) + " - " + Tr(xd::speedrun::RowName(3, s.timer[3])); }
std::string ModsLine() {
  if (s.defaults.mods.empty()) return Tr("no mods");
  return Fmt(Tr("%d mods - %d on"), static_cast<int>(s.defaults.mods.size()), ModsOn());
}
std::string ExtrasLine() { return TimerLine() + " - " + (s.defaults.mods.empty() ? std::string(Tr("no mods")) : Fmt(Tr("mods: %d on"), ModsOn())); }

const char* GroupName(int gi) {
  switch (gi) {
  case 0: return Tr("Poke Spots");
  case 1: return Tr("Trainers");
  case 2: return Tr("Shadow Pokemon");
  case 3: return Tr("Items and shops");
  case 4: return Tr("Moves and abilities");
  case 5: return Tr("Starter");
  case 6: return Tr("Other battles");
  default: return Tr("Which Pokemon");
  }
}
const char* GroupInfo(int gi) {
  switch (gi) {
  case 0: return Tr("The wild Pokemon at the three Poke Spots: which ones, how strong, their types and levels. A: open.");
  case 1: return Tr("The story trainers' teams: which Pokemon, their moves, levels, held items and natures. A: open.");
  case 2: return Tr("Which Pokemon are the Shadow Pokemon you snag. A: open.");
  case 3: return Tr("The items on the ground and what the Poke Marts sell. A: open.");
  case 4: return Tr("TM moves, who learns them, the tutor's moves and abilities. A: open.");
  case 5: return Tr("Your starter instead of Eevee. A: open.");
  case 6: return Tr("The teams of Mt. Battle and the Orre Colosseum. A: open.");
  default: return Tr("Which Pokemon the randomizer may hand out: legendaries and generations. A: open.");
  }
}
int GroupOf(const std::string& id) {
  auto in = [&](std::initializer_list<const char*> l) { for (const char* x : l) if (id == x) return true; return false; };
  if (in({"wild", "wild.similar", "wild.scope", "wild.types", "wild_levels"})) return 0;
  if (in({"trainers", "trainers.similar", "trainers.moves", "trainers.no_dupes", "trainer_levels", "trainer_items", "trainer_natures"})) return 1;
  if (in({"shadow", "shadow.similar", "shadow.keep_lugia"})) return 2;
  if (in({"items.ground", "items.named", "shops"})) return 3;
  if (in({"tm_moves", "tm_compat", "tutor_moves", "abilities", "abilities.family", "abilities.all"})) return 4;
  if (id.rfind("starter", 0) == 0) return 5;
  if (in({"battles_mt", "battles_colosseum", "battle_similar", "battle_moves"})) return 6;
  return 7;
}
bool SwitchHidden(const std::string& id) {
  if (id == "abilities.rules" || id == "learnsets" || id == "learnsets.gen4" || id == "move_kinds_xg" || id == "shadow.moves_cover" ||
      id == "shadow.lugia_dex_order")
    return true;
  return id == "gen4" && xd::xg::Off(xd::xg::Feature::Gen4Pokemon) != nullptr;
}
std::string SwitchGreyWhy(int sw) {
  const engine::randomizer::Settings rs = CodeSettings(s.rCode);
  const std::string& id = Schema().switches[static_cast<size_t>(sw)].id;
  const int parent = SwitchParent(sw);
  if (parent >= 0 && rs.Get(Schema(), Schema().switches[static_cast<size_t>(parent)].id) == 0) {
    const SwitchText* t = SwitchTextOf(Schema().switches[static_cast<size_t>(parent)].id);
    return Fmt(Tr("Turn \"%s\" on first."), t != nullptr ? t->label() : Tr(Schema().switches[static_cast<size_t>(parent)].label.c_str()));
  }
  if (id == "starter.similar" && rs.Get(Schema(), "starter.choice") == 2) return Tr("Not used for \"Eevee family\".");
  if ((id == "gens_4" || id == "abilities.all") && rs.Get(Schema(), "gen4") == 0) return Tr("Turn \"Include Gen 4 Pokemon\" on first.");
  if ((id == "gens_5" || id == "gens_6" || id == "gens_7") && rs.Get(Schema(), "gen57") == 0) return Tr("Turn \"Include Gen 5-7 Pokemon\" on first.");
  if ((id == "battle_similar" || id == "battle_moves") && rs.Get(Schema(), "battles_mt") + rs.Get(Schema(), "battles_colosseum") == 0)
    return Tr("Turn \"Mt. Battle teams\" or \"Orre Colosseum teams\" on first.");
  return {};
}
std::string SwShown(const char* id) {
  const int at = Schema().Find(id);
  if (at < 0) return {};
  const auto& def = Schema().switches[static_cast<size_t>(at)];
  return ChoiceShown(def.choiceNames[std::min(Sw(id), def.Choices() - 1)]);
}
std::string GroupValue(int gi) {
  if (s.rStyle == 0) return Tr("Off");
  switch (gi) {
  case 0: return Sw("wild") == 0 ? Tr("Off") : Sw("wild.similar") != 0 ? Tr("Similar strength") : Tr("Any strength");
  case 1:
    if (Sw("trainers") == 0) return Tr("Off");
    return std::string(Sw("trainers.similar") != 0 ? Tr("Similar") : Tr("Any")) + " - " + (Sw("trainers.moves") != 0 ? Tr("by level") : Tr("moves kept"));
  case 2:
    if (Sw("shadow") == 0) return Tr("Off");
    return std::string(Sw("shadow.similar") != 0 ? Tr("Similar") : Tr("Any")) + " - " + (Sw("shadow.keep_lugia") != 0 ? Tr("Lugia kept") : Tr("Lugia too"));
  case 3: return SwShown("items.ground") + (Sw("shops") != 0 ? std::string(" - ") + Tr("shops") : std::string());
  case 4: {
    int on = 0;
    for (const char* id : {"tm_moves", "tm_compat", "tutor_moves", "abilities"}) on += Sw(id) != 0 ? 1 : 0;
    return on == 0 ? std::string(Tr("Off")) : Fmt(Tr("%d of 4 on"), on);
  }
  case 5: return Sw("starter") == 0 ? Tr("Off") : SwShown("starter.choice");
  case 6:
    if (Sw("battles_mt") + Sw("battles_colosseum") == 0) return Tr("Off");
    return Sw("battles_mt") != 0 && Sw("battles_colosseum") != 0 ? Tr("Both") : Sw("battles_mt") != 0 ? Tr("Mt. Battle") : Tr("Colosseum");
  default: {
    std::string t = std::string(Tr("Legendaries")) + ": " + SwShown("legendaries");
    if (Sw("gen57") != 0) t += " - " + std::string(Tr("Gen 1-7"));
    else if (Sw("gen4") != 0) t += " - " + std::string(Tr("Gen 1-4"));
    return t;
  }
  }
}
NR SwitchRow(int sw) {
  NR n = FromS({Kind::RandomizerSwitch, nullptr, -1, sw});
  const auto& def = Schema().switches[static_cast<size_t>(sw)];
  if (const std::string why = SwitchGreyWhy(sw); !why.empty()) n.grey = true, n.why = why, n.act = nullptr, n.arrows = false;
  const uint32_t count = def.Choices();
  if (count >= 5 && !n.grey) {
    uint32_t v = 0;
    const uint32_t now = std::min(Sw(def.id.c_str()), count - 1);
    std::vector<uint32_t> order;
    for (uint32_t k = 0; k < count; k++) {
      order.push_back(v);
      n.choices.push_back(ChoiceShown(def.choiceNames[v]));
      if (v == now) n.at = static_cast<int>(k);
      v = NextShownChoice(def.id, v, count, false);
    }
    n.pick = [sw, order](int k) {
      SetRandomizerSwitch(sw, order[static_cast<size_t>(k)]);
      s.rStyle = StyleIndexOf(CodeSettings(s.rCode));
    };
  }
  return n;
}

std::vector<NR> RowsOf(int page) {
  std::vector<NR> v;
  const bool xgRules = xd::xg::Off(xd::xg::Feature::Gen4Pokemon) != nullptr;
  switch (page) {
  case kHome: {
    NR from;
    from.label = Tr("Start from");
    from.value = PresetShown();
    from.desc = PresetInfo(g.preset) + " " + Tr("A: pick a ready-made setup. It fills in every page; you can still change any of them.");
    for (int p = 0; p < kMyOwn; p++) from.choices.push_back(PresetName(p));
    from.at = g.preset < kMyOwn ? g.preset : -1;
    from.alignRight = true;
    from.pick = [](int p) {
      ApplyPreset(p, true);
      g.preset = p;
      g.presetSig = SigOf();
      std::fprintf(stderr, "[new game page] start from: %s\n", PresetName(p));
    };
    v.push_back(from);
    v.push_back(Link(Tr("Rules"), RulesLine(), kRules, Tr("How the game plays (Faithful or Enhanced), the battle rules, speed-ups, Exp. Share and PC boxes. A: open.")));
    v.push_back(Link(Tr("Pokemon"), PokemonLine(), kPokemon, Tr("Which Pokemon exist, your starter, more Shadow Pokemon, shiny odds and the randomizer. A: open.")));
    v.push_back(Link(Tr("Challenges"), ChallengesLine(), kChallenges, Tr("Nuzlocke rules, level caps and no items in battle. A: open.")));
    v.push_back(Link(Tr("Looks"), LooksLine(), kLooks, Tr("How the Pokemon look: the game's own models or the ones you made. Looks only, never a battle. A: open.")));
    v.push_back(Link(Tr("Extras"), ExtrasLine(), kExtras, Tr("The speedrun timer and the mods kept with this playthrough. A: open.")));
    NR start;
    start.label = Tr("START");
    start.start = true;
    start.desc = PresetShown() + ": " + Shown(engine::playthrough::DisplayLabel(Chosen())) + ". " + Tr("A: see your playthrough, then begin.");
    v.push_back(start);
    break;
  }
  case kRules: {
    v.push_back(FromS({Kind::Engine}));
    v.back().label = Tr("How it plays");
    {
      NR n;
      n.label = Tr("Battle rules");
      n.value = rp::tx::RuleSetShort(s.choice.ruleSet);
      n.desc = std::string(rp::tx::RuleSetInfo(s.choice.ruleSet)) +
               (rp::tx::RuleSetExpShare(s.choice.ruleSet)[0] != '\0' ? std::string(" ") + rp::tx::RuleSetExpShare(s.choice.ruleSet) : std::string()) +
               (s.choice.ruleSet == "gen5" || s.choice.ruleSet == "gen6" || s.choice.ruleSet == "gen7" ? std::string(" ") + Tr("The Pokemon also learn their moves by level as in that generation.") : std::string());
      if (xgRules) {
        n.grey = true, n.why = rp::Gen4Why();
      } else {
        n.arrows = true;
        n.act = [](bool l, bool r, bool a) { bool c = false; return ActRow({Kind::RuleSet}, l, r && !a, false, c); };
        const std::vector<std::string> ids = rp::RuleSetIds();
        for (size_t k = 0; k < ids.size(); k++) {
          n.choices.push_back(rp::tx::RuleSetName(ids[k]));
          if (ids[k] == s.choice.ruleSet) n.at = static_cast<int>(k);
        }
        n.pick = [ids](int k) {
          const std::string& id = ids[static_cast<size_t>(k)];
          const auto* rs = xd::rulesets::Registry().FindRuleSet(id);
          if (rs == nullptr || !rs->available) g.why = rs != nullptr && !rs->unavailableWhy.empty() ? rs->unavailableWhy : std::string(Tr("Not available yet."));
          else if (id != "xd" && !rp::Gen4Ready()) g.why = rp::Gen4Why();
          else rp::SetRuleSet(id);
        };
        if (!rp::Gen4Ready()) n.why = Fmt(Tr("Only XD original here: %s"), rp::Gen4Why().c_str());
      }
      v.push_back(n);
    }
    {
      NR n;
      bool changeable = false;
      n.label = Tr("Physical/special split");
      n.value = rp::SplitValue(changeable);
      n.desc = Tr("Moves are physical or special by the move, not by its type (Gen 4 and later). Free with XD original; part of Gen 4.");
      if (xgRules) n.grey = true, n.why = rp::Gen4Why();
      else if (!Enhanced()) n.grey = true, n.why = NeedsEnhanced();
      else if (!changeable) n.grey = true, n.why = Tr("Part of the Gen 4 and later battle rules.");
      else {
        n.arrows = true;
        n.act = [](bool l, bool r, bool a) {
          std::string o = s.choice.mechanics.count(xd::rulesets::kSplit) ? s.choice.mechanics[xd::rulesets::kSplit] : "player";
          o = o == "player" ? (r || a ? "on" : "off") : o == "on" ? (l ? "player" : "off") : (l ? "on" : "player");
          if (o == "player") s.choice.mechanics.erase(xd::rulesets::kSplit);
          else s.choice.mechanics[xd::rulesets::kSplit] = o;
          return static_cast<int>(kSoundMove);
        };
      }
      v.push_back(n);
    }
    {
      NR n;
      const bool on = s.choice.MechanicOn(xd::rulesets::Registry(), xd::rulesets::kModernTypes);
      n.label = Tr("Fairy type");
      n.left = Tr("On"), n.right = Tr("Off"), n.set = on ? 0 : 1;
      n.desc = Tr("The Fairy type and the later games' type chart.");
      const std::vector<int> details = rp::DetailRows();
      if (xgRules) n.grey = true, n.why = rp::Gen4Why();
      else if (!Enhanced()) n.grey = true, n.why = NeedsEnhanced();
      else if (std::find(details.begin(), details.end(), 6) == details.end()) n.grey = true, n.why = Tr("Part of the Gen 6 and Gen 7 battle rules.");
      else n.act = [](bool, bool, bool) {
        const bool now = s.choice.MechanicOn(xd::rulesets::Registry(), xd::rulesets::kModernTypes);
        s.choice.mechanics[xd::rulesets::kModernTypes] = now ? "off" : "on";
        return static_cast<int>(kSoundMove);
      };
      v.push_back(n);
    }
    {
      std::string val;
      if (const Row* r = SettingRow("gameplay.text_speed")) {
        const std::string sh = ValueShort(*r);
        val = std::string(Tr("Text")) + " " + (sh.empty() ? ValueText(*r) : sh);
      }
      if (const Row* r = SettingRow("gameplay.fast_forward"); r != nullptr && TwoChoices(*r)) {
        std::string l, rt;
        if (ChoiceNames(*r, l, rt) == 0) val += " - " + std::string(Tr("fast-forward"));
      }
      NR n = Link(Tr("Speed-ups"), Enhanced() ? val : std::string(Tr("Needs Enhanced")), kSpeed,
                  Tr("Text speed, fast-forward and fast battle animations for this playthrough. A: open."));
      if (!Enhanced()) n.grey = true, n.why = NeedsEnhanced();
      v.push_back(n);
    }
    if (Enhanced()) v.push_back(FromS({Kind::PcBoxes}));
    else { v.push_back(GreyS({Kind::PcBoxes}, NeedsEnhanced())); v.back().value = "8"; }
    break;
  }
  case kSpeed:
    for (const char* id : {"gameplay.text_speed", "gameplay.fast_forward", "gameplay.fast_battle_animations", "gameplay.physical_special_split"}) {
      const es::Registry& reg = es::Global();
      const size_t i = reg.Find(id);
      if (i == es::kNoSetting || !reg.Get(i).implemented) continue;
      if (const Row* r = SettingRow(id)) {
        NR n = FromS({Kind::Setting, r});
        if (TwoChoices(*r)) n.set = ChoiceNames(*r, n.left, n.right), n.arrows = false;
        if (!Enhanced()) n.grey = true, n.why = NeedsEnhanced(), n.act = nullptr;
        v.push_back(n);
      }
    }
    break;
  case kPokemon: {
    {
      NR n;
      n.label = Tr("Which Pokemon");
      n.value = rp::tx::PokemonShort(rp::TopGen());
      n.desc = std::string(rp::tx::PokemonInfo(rp::TopGen())) + (rp::FitNote().empty() ? "" : " " + rp::FitNote());
      n.arrows = true;
      n.act = [](bool l, bool r, bool a) { bool c = false; return ActRow({Kind::Pokemon}, l, r && !a, false, c); };
      for (int gen = 3; gen <= 7; gen++) n.choices.push_back(rp::tx::PokemonName(gen));
      n.at = rp::TopGen() - 3;
      n.pick = [](int k) {
        const int top = k + 3;
        if (top >= 4 && !rp::Gen4Ready()) g.why = rp::Gen4Why();
        else if (top >= 5 && !rp::Gen57Ready()) g.why = rp::Gen57Why();
        else rp::SetGens(top);
      };
      if (!rp::Gen4Ready()) n.why = rp::Gen4Why();
      else if (!rp::Gen57Ready()) n.why = rp::Gen57Why();
      if (rp::NextTop(false) == rp::TopGen()) n.arrows = false;
      v.push_back(n);
    }
    {
      NR n;
      const bool on = s.choice.HasGen(4) && s.choice.HasOption(xd::rulesets::kOptionSpots);
      n.label = Tr("Also at the Poke Spots");
      n.left = Tr("On"), n.right = Tr("Off"), n.set = on ? 0 : 1;
      n.desc = Tr("The newer Pokemon also show up at the three Poke Spots.");
      if (!s.choice.HasGen(4)) n.grey = true, n.why = Tr("Needs Gen 4 Pokemon or more: choose them in \"Which Pokemon\".");
      else n.act = [](bool, bool, bool) {
        s.choice.SetOption(xd::rulesets::kOptionSpots, !s.choice.HasOption(xd::rulesets::kOptionSpots));
        return static_cast<int>(kSoundMove);
      };
      v.push_back(n);
    }
    {
      NR n;
      const bool on = s.choice.MechanicOn(xd::rulesets::Registry(), xd::rulesets::kMegaEvolution);
      n.label = Tr("Mega Evolution");
      n.left = Tr("On"), n.right = Tr("Off"), n.set = on ? 0 : 1;
      n.grey = true;
      n.why = Tr("Comes with the Gen 6 and Gen 7 battle rules and the Gen 5-7 Pokemon.");
      n.desc = Tr("Mega Evolution in battle, with the Mega Stones.");
      v.push_back(n);
    }
    {
      NR n;
      n.label = Tr("Starter");
      n.value = s.starterChoose == 0 ? Tr("Eevee") : s.starterTwo != 0 ? Tr("Choose two") : Tr("Choose one");
      n.desc = RowInfo({Kind::Starter}) + " " + RowInfo({Kind::StarterTwo});
      if (const std::string why = StarterBlockedWhy(); !why.empty()) {
        n.grey = true, n.why = why + " " + Tr("Turn its starter switch off to choose your own.");
        n.value = Tr("The randomizer's");
      } else {
        n.arrows = true;
        n.act = [](bool l, bool, bool) {
          int at = s.starterChoose == 0 ? 0 : s.starterTwo != 0 ? 2 : 1;
          at = (at + (l ? 2 : 1)) % 3;
          s.starterChoose = at == 0 ? 0 : 1;
          s.starterTwo = at == 2 ? 1 : 0;
          return static_cast<int>(kSoundMove);
        };
      }
      v.push_back(n);
    }
    if (xd::xg::Off(xd::xg::Feature::Randomizer) == nullptr) {
      NR n = FromS({Kind::MoreShadows});
      n.choices.push_back(Tr("Off"));
      n.at = 0;
      for (int k = 0; k < static_cast<int>(sizeof kShadowPcts / sizeof kShadowPcts[0]); k++) {
        n.choices.push_back(Fmt("%d%%", kShadowPcts[k]));
        if (s.moreShadows >= 5 && s.moreShadowsPct == kShadowPcts[k]) n.at = k + 1;
      }
      n.pick = [](int to) {
        s.moreShadowsNote.clear();
        if (to != 0 && s.moreShadowsSeed == 0) s.moreShadowsSeed = NewSeed() % 1000000000000ull + 1;
        s.moreShadows = to == 0 ? 0 : 7;
        s.moreShadowsPct = to == 0 ? 0 : kShadowPcts[to - 1];
      };
      v.push_back(n);
    }
    {
      NR n = Link(Tr("Shiny"), Enhanced() ? std::string(xd::shiny::kOdds[s.shinyOdds].name) : std::string(Tr("Needs Enhanced")), kShiny,
                  Tr("How often a Pokemon is shiny, and which Pokemon may be shiny at all. A: open."));
      if (!Enhanced()) n.grey = true, n.why = NeedsEnhanced();
      v.push_back(n);
    }
    {
      NR n = Link(Tr("Randomizer"), RandomizerStyleName(s.rStyle), kRando,
                  Tr("Other Pokemon, trainers' teams, items and moves, from a code you can share. A: its own page."));
      if (const char* xg = xd::xg::Off(xd::xg::Feature::Randomizer)) n.grey = true, n.why = Tr(xg);
      v.push_back(n);
    }
    break;
  }
  case kShiny:
    for (Kind k : {Kind::ShinyOdds, Kind::ShinyShadow, Kind::ShinyGift, Kind::ShinySpot}) {
      NR n = Enhanced() ? FromS({k}) : GreyS({k}, NeedsEnhanced());
      if (k == Kind::ShinyOdds && !n.grey) {
        for (int o = 0; o < xd::shiny::kOddsCount; o++) n.choices.push_back(xd::shiny::kOdds[o].name);
        n.at = s.shinyOdds;
        n.pick = [](int o) { s.shinyOdds = o; };
      }
      v.push_back(n);
    }
    break;
  case kRando: {
    NR style = FromS({Kind::Randomizer});
    style.label = Tr("Style");
    style.desc = StyleNote(s.rStyle) + " " + Tr("Makes a new game from your own disc. It is made when you start and can't be changed in a running game.");
    for (int k = 0; k < 5; k++) style.choices.push_back(RandomizerStyleName(k));
    style.at = s.rStyle;
    style.pick = [](int k) { SetRandomizerStyle(k); };
    v.push_back(style);
    if (s.rStyle != 0) {
      v.push_back(FromS({Kind::RandomizerCode}));
      v.back().arrows = false, v.back().alignRight = true, v.back().wide = true;
      v.back().desc = Tr("The code holds the seed and every switch, so a friend who uses the same code gets exactly your game: same Pokemon, same teams, same items. Share it from the launcher's Save page. Left / right or A: a new random seed, which makes a different game. A save keeps its code for good.");
    }
    else { NR c = GreyS({Kind::RandomizerCode}, Tr("Choose a style first.")); c.value = Tr("none"); v.push_back(c); }
    v.back().label = Tr("Code");
    NR paste = Link(Tr("Use a friend's code"), Tr("Type or paste"), kCode,
                    Tr("Type a friend's code (or a seed number), or paste one you copied on the PC. It replaces all the switches with your friend's."));
    if (!s.rMessage.empty()) paste.desc = s.rMessage;
    v.push_back(paste);
    for (int gi = 0; gi < kGroups; gi++) {
      NR n = Link(GroupName(gi), GroupValue(gi), kRGroup + gi, GroupInfo(gi));
      if (s.rStyle == 0) n.grey = true, n.why = Tr("Choose a style first.");
      v.push_back(n);
    }
    break;
  }
  case kChallenges: {
    const int faint = RuleIndex("nuzlocke_faint"), area = RuleIndex("nuzlocke_one_per_area"), cap = RuleIndex("level_cap");
    if (faint >= 0 || area >= 0) {
      const bool f = RuleOn("nuzlocke_faint"), a = RuleOn("nuzlocke_one_per_area");
      v.push_back(Link(Tr("Nuzlocke"), f && a ? Tr("Both rules") : f ? Tr("Fainted is lost") : a ? Tr("One catch per area") : Tr("Off"), kNuz,
                       Tr("A fainted Pokemon is lost, and one catch per area. A: the two rules.")));
    }
    if (cap >= 0) {
      std::string val = RuleOn("level_cap") ? (RuleOn("level_cap_spots") ? Tr("On - Poke Spots too") : Tr("On")) : Tr("Off");
      v.push_back(Link(Tr("Level caps"), val, kCaps, Tr("Your Pokemon can't grow past the next story boss's strongest Pokemon. A: more (Poke Spot Pokemon too).")));
      if (const std::string why = RuleBlockedWhy("level_cap"); !why.empty()) v.back().grey = true, v.back().why = why;
    }
    for (int i = 0; i < static_cast<int>(xd::challenges::Rules().size()); i++) {
      const std::string id = xd::challenges::Rules()[static_cast<size_t>(i)].id;
      if (xd::rulesets::IsOwnedId(id) || id.rfind("nuzlocke_", 0) == 0 || id.rfind("level_cap", 0) == 0) continue;
      if (id == xd::xg::kMoveFixesRule && !xd::xg::On()) continue;
      v.push_back(RuleRow(i));
    }
    break;
  }
  case kNuz:
    for (const char* id : {"nuzlocke_faint", "nuzlocke_one_per_area"}) {
      if (const int i = RuleIndex(id); i >= 0) {
        v.push_back(RuleRow(i));
        v.back().label = std::strcmp(id, "nuzlocke_faint") == 0 ? Tr("Fainted is lost") : Tr("One catch per area");
      }
    }
    break;
  case kCaps:
    for (const char* id : {"level_cap", "level_cap_spots", "level_cap_solo"}) {
      const int i = RuleIndex(id);
      if (i < 0 || (std::strcmp(id, "level_cap_solo") == 0 && !xd::xg::On())) continue;
      v.push_back(RuleRow(i));
      if (std::strcmp(id, "level_cap_spots") == 0) v.back().label = Tr("Poke Spot Pokemon too");
      if (std::strcmp(id, "level_cap_solo") == 0) v.back().label = Tr("Lone bosses let go");
    }
    break;
  case kLooks: {
    NR n;
    n.label = Tr("Pokemon models");
    n.value = rp::tx::StyleName(rp::StyleOf(s.choice.looks));
    n.desc = std::string(rp::tx::StyleOrder(rp::StyleOf(s.choice.looks))) + ". " + Tr("Only pictures change, never a battle.");
    if (g.looksOnly) n.desc += std::string(" ") + Tr("B keeps your choice. The models are read when the game starts: a soft reset or CONTINUE shows a change.");
    n.arrows = true;
    n.act = [](bool l, bool r, bool a) { bool c = false; return ActRow({Kind::Looks}, l, r || a, false, c); };
    v.push_back(n);
    NR src = Link(Tr("Model order"), rp::YouWillSee(), kSources,
                  Tr("Which made models come first, for \"Custom\": each Pokemon uses the first source in the list that has it. A: open."));
    if (rp::StyleOf(s.choice.looks) != "custom") src.grey = true, src.why = Tr("Choose \"Custom\" in Pokemon models first.");
    v.push_back(src);
    v.push_back(Link(Tr("Per Pokemon"), s.choice.looks.overrides.empty() ? std::string(Tr("None pinned")) : Fmt(Tr("%d pinned"), static_cast<int>(s.choice.looks.overrides.size())),
                     kPins, Tr("Pin one Pokemon to a source of models. A pin only changes how that one Pokemon looks, never how it battles. A: open.")));
    break;
  }
  case kSources: {
    const std::vector<std::string> src = rp::SourceRows();
    const std::vector<std::string> ranked = rp::er::Ranked(s.choice.looks, xd::rulesets::Registry());
    for (size_t k = 0; k < src.size(); k++) {
      const std::string id = src[k];
      const bool listed = std::find(ranked.begin(), ranked.end(), id) != ranked.end();
      const bool ready = id != "xy" && rp::SourceReady(id);
      NR n;
      n.label = rp::tx::SourceName(id);
      n.value = id == "xy" ? std::string(Tr("later")) : ready ? (listed ? std::string(Tr("On")) : std::string(Tr("Off"))) : std::string(rp::tx::SourceAdd(id));
      n.desc = Tr("A: on / off. X: move up, Y: move down. The game uses the first source in the list that has a Pokemon, so there are never gaps.");
      if (!ready) n.grey = true, n.why = id == "xy" ? Tr("Not available yet.") : rp::tx::SourceAdd(id);
      else if (id == "xd") n.why.clear();
      if (!n.grey) n.act = [id](bool, bool, bool a) {
        if (!a) return 0;
        std::vector<std::string> list = s.choice.looks.sources;
        auto it = std::find(list.begin(), list.end(), id);
        if (it != list.end() && id != "xd") list.erase(it);
        else if (it == list.end()) list.insert(list.begin(), id);
        s.choice.looks.sources = list;
        return static_cast<int>(kSoundChoose);
      };
      v.push_back(n);
    }
    break;
  }
  case kPins: {
    rp::BuildSpecies();
    for (const rp::Species& sp : rp::sSpecies) {
      NR n;
      n.label = Fmt("#%03d %s", sp.national, sp.name.c_str());
      auto pin = s.choice.looks.overrides.find(sp.national);
      n.value = pin == s.choice.looks.overrides.end() ? std::string(Tr("Your style")) : std::string(rp::tx::SourceShort(pin->second));
      n.arrows = true;
      n.desc = pin != s.choice.looks.overrides.end() ? Fmt(Tr("Pinned: %s always uses %s."), sp.name.c_str(), rp::tx::SourceName(pin->second))
                                                     : Fmt(Tr("%s follows your style (%s)."), sp.name.c_str(), rp::tx::StyleName(rp::StyleOf(s.choice.looks)));
      n.desc += std::string(" ") + Tr("Left / right: the source (only those on this PC). A pin only changes looks, never a battle.");
      const int nat = sp.national;
      n.act = [nat](bool l, bool r, bool a) {
        std::vector<std::string> opts = {""};
        for (const std::string& x : rp::PinSources()) if (x != "xy" && rp::SourceReady(x)) opts.push_back(x);
        auto pin = s.choice.looks.overrides.find(nat);
        const std::string now = pin == s.choice.looks.overrides.end() ? std::string() : pin->second;
        size_t at = std::find(opts.begin(), opts.end(), now) - opts.begin();
        if (at >= opts.size()) at = 0;
        at = (at + (l ? opts.size() - 1 : 1)) % opts.size();
        (void)r, (void)a;
        if (opts[at].empty()) s.choice.looks.overrides.erase(nat);
        else {
          s.choice.looks.overrides[nat] = opts[at];
          if (!s.choice.looks.Says()) s.choice.looks.sources = {"xd"};
        }
        return static_cast<int>(kSoundMove);
      };
      v.push_back(n);
    }
    break;
  }
  case kExtras: {
    v.push_back(Link(Tr("Speedrun timer"), s.timer[0] == 0 ? std::string(Tr("Off")) : TimerLine(), kTimer,
                     Tr("A timer over the picture, kept with this save. Only drawn: the game plays exactly the same with it. A: open.")));
    NR m = Link(Tr("Mods"), s.defaults.mods.empty() ? std::string(Tr("none")) : ModsLine(), kMods,
                Tr("Mods that are chosen at New Game and kept with this save. A: one row per mod you have on."));
    if (s.defaults.mods.empty()) m.grey = true, m.why = Tr("No mods for new playthroughs are installed and switched on in the launcher.");
    v.push_back(m);
    break;
  }
  case kTimer:
    for (int w : {0, 3, 1, 2}) {
      NR n = FromS({Kind::Timer, nullptr, -1, w});
      if (w == 0) n.label = Tr("Timer");
      else if (w == 3) n.label = Tr("Category");
      else if (w == 1) n.label = Tr("Starts at");
      else n.label = Tr("Ends at");
      const int count = xd::speedrun::RowCount(w);
      if (count >= 5) {
        for (int k = 0; k < count; k++) n.choices.push_back(Tr(xd::speedrun::RowName(w, k)));
        n.at = s.timer[w];
        n.pick = [w](int k) { s.timer[w] = k; };
      }
      v.push_back(n);
    }
    break;
  case kMods:
    for (int mi = 0; mi < static_cast<int>(s.defaults.mods.size()); mi++) {
      NR n = FromS({Kind::Mod, nullptr, mi});
      n.label = s.defaults.mods[static_cast<size_t>(mi)].name;
      if (const char* xg = xd::xg::Off(xd::xg::Feature::Mods)) n.grey = true, n.why = Tr(xg), n.act = nullptr;
      v.push_back(n);
      if (!s.defaults.mods[static_cast<size_t>(mi)].on) continue;
      for (int c = 0; c < static_cast<int>(s.defaults.mods[static_cast<size_t>(mi)].choices.size()); c++) {
        NR k = FromS({Kind::ModChoice, nullptr, mi, c});
        k.label = "  " + k.label;
        const xd::pt::ChoiceState& cs = s.defaults.mods[static_cast<size_t>(mi)].choices[static_cast<size_t>(c)];
        if (cs.def.options.size() >= 5) {
          for (size_t o = 0; o < cs.def.options.size(); o++) {
            k.choices.push_back(cs.def.options[o].label);
            if (cs.def.options[o].value == cs.value) k.at = static_cast<int>(o);
          }
          k.pick = [mi, c](int o) {
            xd::pt::ChoiceState& st = s.defaults.mods[static_cast<size_t>(mi)].choices[static_cast<size_t>(c)];
            if (o >= 0 && o < static_cast<int>(st.def.options.size()) && st.offered[static_cast<size_t>(o)]) st.value = st.def.options[static_cast<size_t>(o)].value;
          };
        }
        v.push_back(k);
      }
    }
    break;
  default:
    if (page >= kRGroup && page < kRGroup + kGroups) {
      for (int i = 0; i < static_cast<int>(Schema().switches.size()); i++) {
        const std::string& id = Schema().switches[static_cast<size_t>(i)].id;
        if (SwitchHidden(id) || GroupOf(id) != page - kRGroup) continue;
        v.push_back(SwitchRow(i));
      }
    }
    break;
  }
  return v;
}
NR Rebuilt(const NR& like) {
  for (const NR& n : RowsOf(g.w.page)) {
    if (n.label == like.label) return n;
  }
  return like;
}

const char* TabName(int p) {
  switch (p) {
  case kHome: return Tr("HOME");
  case kRules: return Tr("RULES");
  case kPokemon: return Tr("POKEMON");
  case kChallenges: return Tr("CHALLENGES");
  case kLooks: return Tr("LOOKS");
  default: return Tr("EXTRAS");
  }
}
std::string PageTitle(int p) {
  switch (p) {
  case kSpeed: return Tr("SPEED-UPS");
  case kShiny: return Tr("SHINY");
  case kRando: return Tr("RANDOMIZER");
  case kNuz: return Tr("NUZLOCKE");
  case kCaps: return Tr("LEVEL CAPS");
  case kSources: return Tr("MODEL ORDER");
  case kPins: return Tr("PER POKEMON");
  case kTimer: return Tr("SPEEDRUN TIMER");
  case kMods: return Tr("MODS");
  case kSummary: return Tr("YOUR PLAYTHROUGH");
  case kCode: return Tr("A FRIEND'S CODE");
  default:
    if (p >= kRGroup && p < kRGroup + kGroups) return Upper(GroupName(p - kRGroup));
    return Tr("NEW GAME");
  }
}
std::string PathOf() {
  std::string t;
  std::vector<int> pages;
  if (g.w.page != kSummary) for (const Where& w : g.back) pages.push_back(w.page);
  pages.push_back(g.w.page);
  for (int p : pages) {
    if (p == kHome) continue;
    t += (t.empty() ? "" : " > ") + (p < kTabs ? std::string(TabName(p)) : PageTitle(p));
  }
  return t;
}

constexpr int kSHead = 0, kSPage = 1, kSTab = 2, kSPath = 8, kSLabel = 9, kSValue = 16, kSLeft = 23, kSRight = 30, kSStart = 37, kSChange = 38,
              kSBox = 40, kSSumKey = 50, kSSumVal = 58, kSCodeLine = 66, kSWhy = 97, kSDesc = 96;
constexpr int kWhyLines = 1, kSumLines = 8;
constexpr int kCodeCols = 10;
const char kCodeKeys[] = "0123456789ABCDEFGHJKLMNPQRSTUVWXYZ-";
constexpr int kCodeChars = sizeof kCodeKeys - 1, kCodeActions = 4;
constexpr int kCodeCells = kCodeChars + kCodeActions;

struct Layout {
  int head = -1, page = -1, pageL = -1, pageR = -1, path = -1, tabs[kTabs] = {}, tabLine = -1;
  int bar[kRowsShown] = {}, label[kRowsShown] = {}, value[kRowsShown] = {}, left[kRowsShown] = {}, right[kRowsShown] = {};
  int choice1[kRowsShown] = {}, choice2[kRowsShown] = {}, wide[kRowsShown][3] = {}, link[kRowsShown] = {};
  int arrowL = -1, arrowR = -1, moreUp = -1, moreDown = -1, descMore = -1;
  int start = -1, startCursor = -1, startText = -1, change = -1, changeCursor = -1, changeText = -1, ball = -1, ballRed = -1;
  int why[kWhyLines] = {}, desc = -1;
  int sumBack = -1, sumKey[kSumLines] = {}, sumVal[kSumLines] = {};
  int codeLine[3] = {}, codeText = -1, codeCell[kCodeCells] = {}, codeSel[3] = {};
  int cover = -1;
} L;

int TextItem(int slot, int x, int y, int w, int h) { return ::real::TextItem(slot, x, y, w, h); }

void Build() {
  ::real::sItems.clear();
  ::real::L = ::real::Layout();
  L = Layout();
  using ::real::title::GameAdd;
  using ::real::title::GameY;
  Box(0, 0, 0, -200, -100, 1040, 680, 255);
  GameAdd(kOptBgTop, -200, GameY(kOptBgTop), 1040);
  GameAdd(kOptBgBottom, -200, GameY(kOptBgBottom), 1040);
  GameAdd(kOptPanel);
  for (int i = kOptDescFirst; i <= kOptDescLast; i++) GameAdd(i);
  GameAdd(kOptHeader, -200, GameY(kOptHeader), 1040);
  L.head = TextItem(kSHead, 82, 38, 300, 26);
  L.page = TextItem(kSPage, 400, 38, 200, 26);
  L.pageL = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, 10, 17);
  L.pageR = Piece(kArrowsT, 2, 15, 10, 17, 0, 42, -10, 17);
  for (int t = 0; t < kTabs; t++) L.tabs[t] = TextItem(kSTab + t, 83, 70, 120, 18);
  L.tabLine = Box(0xF8, 0xA8, 0x30, 83, 88, 40, 2, 255);
  L.path = TextItem(kSPath, 83, 70, 500, 18);
  for (int i = 0; i < kRowsShown; i++) {
    const int y = kTop + kPitch * i, mid = y + kBarH / 2, boxY = mid - 12;
    L.bar[i] = GameAdd(kOptRowBar, 0, y, 640, kBarH, 0);
    L.choice1[i] = GameAdd(kOptChoice, 321, boxY, INT_MIN, INT_MIN, 0);
    L.choice2[i] = GameAdd(kOptChoice2, 449, boxY, INT_MIN, INT_MIN, 0);
    ::real::title::Sliced(kOptChoice, 321, boxY, 249, 14, L.wide[i]);
    L.label[i] = TextItem(kSLabel + i, 74, mid - 13, 240, 26);
    L.value[i] = TextItem(kSValue + i, 321, mid - 13, 249, 26);
    L.left[i] = TextItem(kSLeft + i, 321, mid - 13, 121, 26);
    L.right[i] = TextItem(kSRight + i, 449, mid - 13, 121, 26);
    L.link[i] = Piece(kArrowsT, 2, 15, 10, 17, 560, mid - 8, -10, 17, 0);
  }
  L.arrowL = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, 10, 17, 0);
  L.arrowR = Piece(kArrowsT, 2, 15, 10, 17, 0, 0, -10, 17, 0);
  L.moreUp = Piece(kArrowsT, 23, 1, 13, 8, 314, 90, 13, 8, 0);
  L.moreDown = Piece(kArrowsT, 23, 48, 13, 8, 314, 330, 13, 8, 0);
  L.start = GameAdd(kOptExit, 248, 298, INT_MIN, INT_MIN, 0);
  L.startCursor = GameAdd(kOptExitCursor, 245, 295, INT_MIN, INT_MIN, 0);
  L.startText = TextItem(kSStart, 248, 301, 144, 26);
  L.change = GameAdd(kOptExit, 336, 298, INT_MIN, INT_MIN, 0);
  L.changeCursor = GameAdd(kOptExitCursor, 333, 295, INT_MIN, INT_MIN, 0);
  L.changeText = TextItem(kSChange, 336, 301, 144, 26);
  L.ballRed = Piece(kCursorT, 1, 1, 18, 18, 226, 305, 18, 18, 0);
  L.ball = Piece(kCursorT, 101, 1, 18, 18, 226, 305, 18, 18, 0);
  L.sumBack = Box(0x10, 0x10, 0x14, 64, 96, 512, 196, 0);
  for (int i = 0; i < kSumLines; i++) {
    L.sumKey[i] = TextItem(kSSumKey + i, 76, 102 + 23 * i, 110, 20);
    L.sumVal[i] = TextItem(kSSumVal + i, 202, 102 + 23 * i, 370, 20);
  }
  ::real::title::Sliced(kOptChoice, 96, 100, 448, 14, L.codeLine);
  L.codeText = TextItem(kSCodeLine, 110, 101, 420, 26);
  for (int c = 0; c < kCodeCells; c++) {
    const int col = c < kCodeChars ? c % kCodeCols : (c - kCodeChars), row = c < kCodeChars ? c / kCodeCols : 4;
    const int x = c < kCodeChars ? 108 + 44 * col : 104 + 110 * col;
    L.codeCell[c] = TextItem(kSLabel + c, x, 140 + 32 * row, 100, 26);
  }
  L.codeSel[0] = Piece(kCursorT, 47, 2, 14, 28, 0, 0, 14, 28, 0);
  L.codeSel[1] = Piece(kCursorT, 62, 2, 8, 28, 0, 0, 20, 28, 0);
  L.codeSel[2] = Piece(kCursorT, 47, 2, 14, 28, 0, 0, -14, 28, 0);
  L.why[0] = TextItem(kSWhy, 90, 352, 452, 80);
  L.desc = TextItem(kSDesc, 90, 352, 452, 80);
  L.descMore = Piece(kArrowsT, 23, 48, 13, 8, 538, 420, 13, 8, 0);
  L.cover = Box(0, 0, 0, -200, -100, 1040, 680, 255);
  ::real::sItems[0].b0 |= 0x80;
}

constexpr int kDescFont = 3, kTabFont = 2;
constexpr int kDescRoom = 446, kDescLines = 3, kLinePitch = 24;
std::string ForFont(std::string s, int font) {
  for (char& c : s) {
    if (c == ';' && !xd::fontx::Has(';')) c = ',';
    else if (c == '"' && font >= 2 && !xd::fontx::Has('"')) c = '\'';
  }
  return s;
}
void FillDesc(const std::string& why, const std::string& text) {
  if (why + "|" + text != g.desc) g.desc = why + "|" + text, g.descPage = 0, g.descFrames = 0;
  const std::vector<std::string> w = ::real::Wrap(ForFont(why, kDescFont), kDescRoom, kDescFont);
  const std::vector<std::string> t = ::real::Wrap(ForFont(text, kDescFont), kDescRoom, kDescFont);
  std::vector<std::pair<std::string, bool>> lines;
  for (const std::string& x : w) lines.push_back({x, true});
  for (const std::string& x : t) lines.push_back({x, false});
  const int pages = std::max(1, (static_cast<int>(lines.size()) + kDescLines - 1) / kDescLines);
  if (++g.descFrames >= 120) g.descFrames = 0, g.descPage = (g.descPage + 1) % pages;
  g.descPage = std::min(g.descPage, pages - 1);
  int firstWhite = -1;
  std::string white, orange;
  for (int k = 0; k < kDescLines; k++) {
    const size_t li = static_cast<size_t>(g.descPage * kDescLines + k);
    if (li >= lines.size()) break;
    if (lines[li].second && firstWhite < 0) {
      orange += (orange.empty() ? "" : "\n") + lines[li].first;
    } else {
      if (firstWhite < 0) firstWhite = k;
      white += (white.empty() ? "" : "\n") + lines[li].first;
    }
  }
  SetMsg(L.why[0], pw::SetText(kSWhy, orange, kDescFont));
  Show(L.why[0], !orange.empty(), 90, 352);
  TintRgb(L.why[0], 0xF8, 0xB0, 0x30);
  SetMsg(L.desc, pw::SetText(kSDesc, white, kDescFont));
  Show(L.desc, !white.empty(), 90, 352 + kLinePitch * std::max(0, firstWhite));
  Show(L.descMore, pages > 1);
}

void HideList() {
  for (int k = 0; k < kRowsShown; k++) {
    Show(L.bar[k], false), Show(L.label[k], false), Show(L.value[k], false), Show(L.left[k], false), Show(L.right[k], false);
    Show(L.choice1[k], false), Show(L.choice2[k], false), Show(L.link[k], false);
    for (int p = 0; p < 3; p++) Show(L.wide[k][p], false);
  }
  Show(L.arrowL, false), Show(L.arrowR, false), Show(L.moreUp, false), Show(L.moreDown, false);
}
void HideButtons() {
  Show(L.start, false), Show(L.startCursor, false), Show(L.startText, false), Show(L.ball, false), Show(L.ballRed, false);
  Show(L.change, false), Show(L.changeCursor, false), Show(L.changeText, false);
}
void HideSummary() {
  Show(L.sumBack, false);
  for (int i = 0; i < kSumLines; i++) Show(L.sumKey[i], false), Show(L.sumVal[i], false);
}
void HideCode() {
  for (int k = 0; k < 3; k++) Show(L.codeLine[k], false), Show(L.codeSel[k], false);
  Show(L.codeText, false);
  for (int c = 0; c < kCodeCells; c++) Show(L.codeCell[c], false);
}
void Button(int item, int cursor, int text, int slot, const std::string& word, int x, bool sel) {
  Show(item, true, x, 298);
  Show(cursor, sel, x - 3, 295);
  const uint32_t id = pw::SetText(slot, word);
  SetMsg(text, id);
  Show(text, true, x + (144 - pw::TextWidth(id)) / 2, 301);
  if (sel) Show(L.ballRed, true, x - 22, 305), Show(L.ball, true, x - 22, 305);
}

void FillHeader() {
  const bool sub = g.w.page >= kTabs;
  SetMsg(L.head, pw::SetText(kSHead, sub && g.w.page != kSummary ? PageTitle(g.w.page) : g.looksOnly ? std::string(Tr("PLAYTHROUGH LOOKS")) : std::string(Tr("NEW GAME"))));
  const bool named = !sub && g.w.page != kHome && !g.looksOnly;
  if (named) {
    const uint32_t pm = pw::SetText(kSPage, TabName(g.w.page));
    const int w = pw::TextWidth(pm);
    SetMsg(L.page, pm);
    Show(L.page, true, 566 - w, 38);
    Show(L.pageL, true, 566 - w - 18, 42);
    Show(L.pageR, true, 574, 42);
  } else {
    Show(L.page, false), Show(L.pageL, false), Show(L.pageR, false);
  }
  int x = 83;
  for (int t = 0; t < kTabs; t++) {
    const uint32_t id = pw::SetText(kSTab + t, TabName(t), kTabFont);
    SetMsg(L.tabs[t], id);
    const int w = pw::TextWidth(id);
    Show(L.tabs[t], !sub && !g.looksOnly, x, 70);
    Tint(L.tabs[t], t == g.w.page ? 0xFF : 0x90);
    if (t == g.w.page) Show(L.tabLine, !sub && !g.looksOnly, x - 1, 88, w + 2);
    x += w + 13;
  }
  if (sub || g.looksOnly) Show(L.tabLine, false);
  Show(L.path, sub);
  if (sub) {
    SetMsg(L.path, pw::SetText(kSPath, PathOf(), kTabFont));
    TintRgb(L.path, 0xF8, 0xB0, 0x30);
  }
}

std::vector<NR> sRows;

void FillList() {
  const int n = static_cast<int>(sRows.size());
  const bool home = g.w.page == kHome;
  const int listed = home ? n - 1 : n;
  g.w.cursor = std::clamp(g.w.cursor, 0, std::max(0, n - 1));
  const int listCursor = std::min(g.w.cursor, std::max(0, listed - 1));
  g.w.first = std::clamp(g.w.first, std::max(0, listCursor - kRowsShown + 1), listCursor);
  g.w.first = std::clamp(g.w.first, 0, std::max(0, listed - kRowsShown));
  Show(L.arrowL, false), Show(L.arrowR, false);
  for (int k = 0; k < kRowsShown; k++) {
    const int at = g.w.first + k;
    const int y = kTop + kPitch * k, mid = y + kBarH / 2;
    const bool here = at < listed;
    const NR* r = here ? &sRows[static_cast<size_t>(at)] : nullptr;
    const bool sel = here && at == g.w.cursor;
    const bool grey = here && r->grey;
    Show(L.bar[k], sel);
    Show(L.label[k], here);
    if (here) {
      uint32_t lm = pw::SetText(kSLabel + k, r->label);
      int valueX = 321;
      if (r->set >= 0) valueX = 321;
      else if (r->wide) valueX = 321;
      else if (r->to >= 0 || r->alignRight) valueX = 556 - pw::TextWidth(pw::SetText(kSValue + k, r->value));
      else if (!r->value.empty() && !(sel && r->arrows && !grey)) valueX = 321 + (249 - std::min(249 - 10, pw::TextWidth(pw::SetText(kSValue + k, r->value)))) / 2;
      const int room = valueX - 8 - 74;
      const bool small = pw::TextWidth(lm) > room;
      if (small) lm = ::real::NarrowText(kSLabel + k, r->label, room);
      SetMsg(L.label[k], lm);
      Show(L.label[k], true, 74, small ? mid - 10 : mid - 13);
      Tint(L.label[k], grey ? 0x70 : 0xFF);
    }
    const bool two = here && r->set >= 0;
    Show(L.choice1[k], two && !grey && r->set == 0);
    Show(L.choice2[k], two && !grey && r->set == 1);
    Show(L.left[k], two), Show(L.right[k], two);
    if (two) {
      const uint32_t lid = pw::SetText(kSLeft + k, r->left), rid = pw::SetText(kSRight + k, r->right);
      SetMsg(L.left[k], lid), SetMsg(L.right[k], rid);
      Show(L.left[k], true, 321 + (121 - pw::TextWidth(lid)) / 2, mid - 13);
      Show(L.right[k], true, 449 + (121 - pw::TextWidth(rid)) / 2, mid - 13);
      Tint(L.left[k], grey ? 0x70 : r->set == 0 ? 0xFF : 0x90), Tint(L.right[k], grey ? 0x70 : r->set == 1 ? 0xFF : 0x90);
      if (sel && !grey) TintRgb(r->set == 0 ? L.left[k] : L.right[k], 0xF8, 0xB0, 0x30);
    }
    const bool link = here && r->to >= 0;
    Show(L.link[k], link, 560, mid - 8);
    if (link) Tint(L.link[k], grey ? 0x70 : 0xFF);
    const bool single = here && !two && !r->value.empty();
    const bool oval = single && sel && !grey && !link && r->arrows;
    for (int p = 0; p < 3; p++) Show(L.wide[k][p], oval);
    Show(L.value[k], single);
    if (single) {
      uint32_t vm = pw::SetText(kSValue + k, r->value);
      const bool right = link || r->alignRight;
      const int room = r->wide ? 556 - 74 - 12 - pw::TextWidth(pw::SetText(kSLabel + k, r->label)) : right ? 556 - 330 : (sel && r->arrows && !grey) ? 249 - 60 : 249 - 10;
      const bool narrowV = pw::TextWidth(vm) > room;
      if (narrowV) vm = ::real::NarrowText(kSValue + k, r->value, room);
      SetMsg(L.value[k], vm);
      const int vw = pw::TextWidth(vm);
      Show(L.value[k], true, right ? 556 - vw : 321 + (249 - vw) / 2, narrowV ? mid - 10 : mid - 13);
      if (grey) Tint(L.value[k], 0x70);
      else if (sel) TintRgb(L.value[k], 0xF8, 0xB0, 0x30);
      else Tint(L.value[k], 0xFF);
    }
    if (sel && oval && r->arrows) {
      Show(L.arrowL, true, 321 + 14, mid - 8);
      Show(L.arrowR, true, 321 + 249 - 24, mid - 8);
    }
  }
  Show(L.moreUp, g.w.first > 0);
  Show(L.moreDown, g.w.first + kRowsShown < listed);
  HideButtons();
  if (home) Button(L.start, L.startCursor, L.startText, kSStart, Tr("START"), 248, g.w.cursor == n - 1);
  const NR* cur = n > 0 ? &sRows[static_cast<size_t>(g.w.cursor)] : nullptr;
  if (cur != nullptr) FillDesc(!g.why.empty() ? g.why : cur->why, cur->desc);
  else FillDesc("", "");
}

void FillSummary() {
  const engine::playthrough::Setup setup = Chosen();
  std::vector<std::pair<std::string, std::string>> lines;
  std::string rules = RulesLine();
  if (Enhanced()) rules += " - " + std::string(Tr("speed-ups"));
  lines.push_back({Tr("RULES"), rules});
  lines.push_back({Tr("POKEMON"), PokemonLine()});
  {
    std::string more;
    if (s.moreShadows != 0) more = Fmt(Tr("%d%% more Shadow Pokemon"), s.moreShadowsPct);
    if (Enhanced() && s.shinyOdds != 0) more += (more.empty() ? "" : " - ") + std::string(Tr("shiny")) + " " + xd::shiny::kOdds[s.shinyOdds].name;
    if (!more.empty()) lines.push_back({"", more});
  }
  if (s.rStyle != 0) lines.push_back({Tr("RANDOMIZER"), std::string(RandomizerStyleName(s.rStyle)) + " - " + s.rCode});
  lines.push_back({Tr("CHALLENGES"), ChallengesLine()});
  lines.push_back({Tr("LOOKS"), LooksLine()});
  lines.push_back({Tr("EXTRAS"), ExtrasLine()});
  Show(L.sumBack, true);
  for (int i = 0; i < kSumLines; i++) {
    const bool here = i < static_cast<int>(lines.size());
    Show(L.sumKey[i], here), Show(L.sumVal[i], here);
    if (!here) continue;
    SetMsg(L.sumKey[i], pw::SetText(kSSumKey + i, lines[static_cast<size_t>(i)].first, kTabFont));
    TintRgb(L.sumKey[i], 0xF8, 0xB0, 0x30);
    const std::string val = ForFont(lines[static_cast<size_t>(i)].second, kDescFont);
    uint32_t vid = pw::SetText(kSSumVal + i, val, kDescFont);
    if (pw::TextWidth(vid) > 366) vid = ::real::NarrowText(kSSumVal + i, val, 366);
    SetMsg(L.sumVal[i], vid);
    Show(L.sumKey[i], true, 76, 104 + 23 * i);
    Show(L.sumVal[i], true, 202, 102 + 23 * i);
  }
  HideButtons();
  Button(L.start, L.startCursor, L.startText, kSStart, Tr("START"), 170, !g.summaryOnChange);
  Button(L.change, L.changeCursor, L.changeText, kSChange, Tr("CHANGE"), 336, g.summaryOnChange);
  std::string notes;
  if (s.starterChoose != 0 && StarterBlockedWhy().empty()) notes += Tr("Choosing your starter marks this playthrough \"cheats used\".");
  if (xd::pt::NeedsRestart(setup)) notes += (notes.empty() ? "" : " ") + std::string(Tr("The game starts again once for this setup: then choose NEW GAME again."));
  FillDesc(notes, Shown(engine::playthrough::DisplayLabel(setup)) + (s.defaults.restarted ? ". " + RowInfo({Kind::Start}) : std::string()));
}

const char* CodeAction(int k) {
  switch (k) {
  case 0: return Tr("DEL");
  case 1: return Tr("PASTE");
  case 2: return Tr("CLEAR");
  default: return Tr("OK");
  }
}
void FillCode() {
  for (int k = 0; k < 3; k++) Show(L.codeLine[k], true);
  const std::string typed = g.code + "_";
  uint32_t id = pw::SetText(kSCodeLine, typed);
  if (pw::TextWidth(id) > 420) id = ::real::NarrowText(kSCodeLine, typed, 420);
  SetMsg(L.codeText, id);
  Show(L.codeText, true, 320 - pw::TextWidth(id) / 2, 101);
  for (int c = 0; c < kCodeCells; c++) {
    const std::string t = c < kCodeChars ? std::string(1, kCodeKeys[c]) : std::string(CodeAction(c - kCodeChars));
    const uint32_t tid = pw::SetText(kSLabel + c, t);
    SetMsg(L.codeCell[c], tid);
    const int col = c < kCodeChars ? c % kCodeCols : (c - kCodeChars), row = c < kCodeChars ? c / kCodeCols : 4;
    const int cx = c < kCodeChars ? 108 + 44 * col + 11 : 104 + 110 * col + 50;
    const int w = pw::TextWidth(tid);
    Show(L.codeCell[c], true, cx - w / 2, 140 + 32 * row);
    if (c == g.codeCursor) {
      TintRgb(L.codeCell[c], 0xF8, 0xB0, 0x30);
      const int pw2 = std::max(16, w + 12);
      Show(L.codeSel[0], true, cx - pw2 / 2 - 14, 139 + 32 * row);
      Show(L.codeSel[1], true, cx - pw2 / 2, 139 + 32 * row, pw2);
      Show(L.codeSel[2], true, cx + pw2 / 2, 139 + 32 * row);
    } else {
      Tint(L.codeCell[c], 0xFF);
    }
  }
  FillDesc(g.codeMessage, Tr("Type the code your friend sent you (letters, digits and dashes) or a seed number. B rubs out, START or OK takes it. "
                             "PASTE takes a code you copied on the PC."));
}

float SlideShown() {
  auto ease = [](float t) { t = std::clamp(t, 0.f, 1.f); return 1.f - (1.f - t) * (1.f - t); };
  return ease(static_cast<float>(g.frames) / 8.f) * (1.f - ease(static_cast<float>(g.closing) / 6.f));
}

void Fill() {
  FillHeader();
  if (g.w.page == kSummary) {
    HideList(), HideCode();
    FillSummary();
  } else if (g.w.page == kCode) {
    HideList(), HideButtons(), HideSummary();
    FillCode();
  } else {
    HideSummary(), HideCode();
    sRows = RowsOf(g.w.page);
    FillList();
  }
  ::real::SetDim(L.cover, static_cast<uint8_t>(255.f * (1.f - SlideShown())));
}

namespace box {
constexpr int32_t kBox = 0xAE;
bool sOpen = false;
std::string sRow;
int sCount = 0;
void Start(const NR& r, int rowTop) {
  std::vector<int32_t> ids;
  int widest = 0;
  for (size_t k = 0; k < r.choices.size() && k < 10; k++) {
    const uint32_t id = pw::SetText(kSBox + static_cast<int>(k), r.choices[k]);
    widest = std::max(widest, pw::TextWidth(id));
    ids.push_back(static_cast<int32_t>(id));
  }
  sCount = static_cast<int>(ids.size());
  s32 start = std::clamp(r.at, 0, sCount - 1);
  const int height = 37 * sCount + 6;
  const int y = std::clamp(rowTop - height / 2 + 15, 45, std::max(45, 470 - height + 15));
  const int x = std::min(::real::kValueRight + 50, 630 - (widest + 87) + 25);
  menuOpenCustom(kBox, windowGetActiveID(), &start, 0, 0, 6, static_cast<uint8_t>(0), ids.data(), static_cast<s32>(sCount), static_cast<s32>(sCount),
                 static_cast<uint8_t>(1), 1);
  ::real::menuSetPosition(kBox, static_cast<s16>(x), static_cast<s16>(y));
  sOpen = true;
  sRow = r.label;
  std::fprintf(stderr, "[new game page] %s: the game's choice box with %d line(s)\n", r.label.c_str(), sCount);
}
int Tick(uint16_t pressed, bool& closed, bool& moved) {
  closed = moved = false;
  if (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
    const int at = std::clamp(static_cast<int>(::real::menuGetCursor(kBox)), 0, sCount - 1);
    ::real::menuSetCursor(kBox, static_cast<s8>((pressed & PAD_BUTTON_UP) ? (at + sCount - 1) % sCount : (at + 1) % sCount));
    moved = true;
  }
  if ((pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) == 0) return -1;
  const s32 at = ::real::menuGetCursor(kBox);
  menuCloseCustom(kBox, 0, 0);
  sOpen = false;
  closed = true;
  return (pressed & PAD_BUTTON_A) ? static_cast<int>(at) : -1;
}
}

void Log(const char* what) { std::fprintf(stderr, "[new game page] %s: %s\n", what, g.w.page < kTabs ? TabName(g.w.page) : PageTitle(g.w.page).c_str()); }
void Enter(int page) {
  g.back.push_back(g.w);
  g.w = Where{page, 0, 0};
  if (page == kCode) g.code.clear(), g.codeCursor = 0, g.codeMessage.clear();
  Log("open");
}
void Tab(int page) {
  if (g.w.page < kTabs) g.tabCursor[g.w.page] = g.w.cursor;
  g.back.clear();
  g.w = Where{page, page == kHome ? static_cast<int>(RowsOf(kHome).size()) - 1 : g.tabCursor[page], 0};
  Log("page");
}
void Back() {
  if (!g.back.empty()) {
    g.w = g.back.back();
    g.back.pop_back();
  } else {
    Tab(kHome);
  }
  Log("back to");
}

int CodeTick(uint16_t rep, uint16_t pressed) {
  int sound = 0;
  const int rows = (kCodeChars + kCodeCols - 1) / kCodeCols;
  int col = g.codeCursor < kCodeChars ? g.codeCursor % kCodeCols : (g.codeCursor - kCodeChars) * 2 + 1;
  int row = g.codeCursor < kCodeChars ? g.codeCursor / kCodeCols : rows;
  auto place = [&] {
    if (row >= rows) g.codeCursor = kCodeChars + std::clamp(col / 2, 0, kCodeActions - 1);
    else g.codeCursor = std::min(row * kCodeCols + col, kCodeChars - 1);
  };
  if (rep & PAD_BUTTON_UP) row = (row + rows) % (rows + 1), place(), sound = kSoundMove;
  if (rep & PAD_BUTTON_DOWN) row = (row + 1) % (rows + 1), place(), sound = kSoundMove;
  if (rep & PAD_BUTTON_LEFT) {
    if (row >= rows) g.codeCursor = kCodeChars + (g.codeCursor - kCodeChars + kCodeActions - 1) % kCodeActions;
    else col = (col + kCodeCols - 1) % kCodeCols, place();
    sound = kSoundMove;
  }
  if (rep & PAD_BUTTON_RIGHT) {
    if (row >= rows) g.codeCursor = kCodeChars + (g.codeCursor - kCodeChars + 1) % kCodeActions;
    else col = (col + 1) % kCodeCols, place();
    sound = kSoundMove;
  }
  auto take = [&] {
    std::string code, error;
    if (g.code.empty()) {
      g.codeMessage = Tr("Type a code first.");
      return false;
    }
    if (!xd::randomizer::NormalizeCode(g.code, code, error)) {
      g.codeMessage = Fmt(Tr("That is not a randomizer code (%s)."), error.c_str());
      return false;
    }
    s.rCode = code;
    s.rStyle = StyleIndexOf(CodeSettings(code));
    s.rMessage = Fmt(Tr("Code taken: %s."), code.c_str());
    std::fprintf(stderr, "[new game page] code typed: %s\n", code.c_str());
    return true;
  };
  if (pressed & PAD_BUTTON_A) {
    sound = kSoundChoose;
    if (g.codeCursor < kCodeChars) {
      if (g.code.size() < 44) g.code += kCodeKeys[g.codeCursor];
    } else if (g.codeCursor == kCodeChars) {
      if (!g.code.empty()) g.code.pop_back();
    } else if (g.codeCursor == kCodeChars + 1) {
      const std::string was = s.rCode;
      PasteRandomizerCode();
      if (s.rCode != was) { Back(); return kSoundChoose; }
      g.codeMessage = s.rMessage;
    } else if (g.codeCursor == kCodeChars + 2) {
      g.code.clear();
    } else if (take()) {
      Back();
    }
  } else if (pressed & PAD_BUTTON_B) {
    if (g.code.empty()) { Back(); return kSoundBack; }
    g.code.pop_back();
    sound = kSoundBack;
  } else if ((pressed & PAD_BUTTON_START) && take()) {
    Back();
    sound = kSoundChoose;
  }
  return sound;
}

void RowLog(const NR& before, const char* key) {
  static const bool on = std::getenv("XD_NEWGAME_ROW_LOG") != nullptr;
  if (!on) return;
  const NR after = Rebuilt(before);
  auto text = [](const NR& n) { return n.set >= 0 ? (n.set == 0 ? "[" + n.left + "] " + n.right : n.left + " [" + n.right + "]") : n.value; };
  std::fprintf(stderr, "[newgame row] %s %s: \"%s\" -> \"%s\"%s\n", before.label.c_str(), key, text(before).c_str(), text(after).c_str(),
               text(before) == text(after) ? " (UNCHANGED)" : "");
}

bool Tick(uint16_t held, uint16_t pressed) {
  g.frames++;
  if (g.closing > 0) {
    if (++g.closing > 6) return false;
    Fill();
    return true;
  }
  static uint16_t lastHeld = 0;
  static int repeatWait = 0;
  uint16_t rep = pressed;
  const uint16_t dirs = held & (PAD_BUTTON_UP | PAD_BUTTON_DOWN | PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT);
  if ((pressed & dirs) != 0) repeatWait = 8;
  else if (dirs != 0 && dirs == (lastHeld & dirs) && --repeatWait <= 0) repeatWait = 3, rep |= dirs;
  lastHeld = held;
  int sound = 0;
  if (box::sOpen) {
    bool closed = false, moved = false;
    const int at = box::Tick(pressed, closed, moved);
    if (closed && at >= 0) {
      sRows = RowsOf(g.w.page);
      for (const NR& r : sRows) {
        if (r.label != box::sRow || !r.pick) continue;
        g.why.clear();
        r.pick(at);
        RowLog(r, "box");
        break;
      }
    }
    if (closed) PlayMenuSound(kTitleMenu, at >= 0 ? kSoundChoose : kSoundBack);
    else if (moved) PlayMenuSound(kTitleMenu, kSoundMove);
    Fill();
    return true;
  }
  if (g.w.page == kCode) {
    sound = CodeTick(rep, pressed);
  } else if (g.w.page == kSummary) {
    if (rep & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) g.summaryOnChange = !g.summaryOnChange, sound = kSoundMove;
    if (pressed & PAD_BUTTON_B) Back(), sound = kSoundBack;
    else if ((pressed & PAD_BUTTON_START) || ((pressed & PAD_BUTTON_A) && !g.summaryOnChange)) {
      g.done = true, g.closing = 1;
      PlayMenuSound(kTitleMenu, kSoundChoose);
      std::fprintf(stderr, "[new game page] START\n");
      Fill();
      return true;
    } else if (pressed & PAD_BUTTON_A) {
      g.back.clear();
      Tab(kHome);
      sound = kSoundChoose;
    }
  } else if (g.looksOnly && (pressed & PAD_BUTTON_START)) {
    g.quit = true, g.closing = 1;
    PlayMenuSound(kTitleMenu, kSoundBack);
    Fill();
    return true;
  } else if (pressed & PAD_BUTTON_START) {
    Enter(kSummary);
    g.summaryOnChange = false;
    sound = kSoundChoose;
  } else if (pressed & PAD_BUTTON_B) {
    if ((g.w.page == kHome || (g.looksOnly && g.w.page == kLooks)) && g.back.empty()) {
      g.quit = true, g.closing = 1;
      PlayMenuSound(kTitleMenu, kSoundBack);
      Fill();
      return true;
    }
    Back();
    sound = kSoundBack;
  } else if ((pressed & (PAD_TRIGGER_L | PAD_TRIGGER_R)) && g.w.page < kTabs && !g.looksOnly) {
    Tab((g.w.page + ((pressed & PAD_TRIGGER_R) ? 1 : kTabs - 1)) % kTabs);
    pw::PlayGameSound(0x44D);
  } else {
    sRows = RowsOf(g.w.page);
    const int n = static_cast<int>(sRows.size());
    if (n > 0) {
      const int before = g.w.cursor;
      if (rep & PAD_BUTTON_UP) g.w.cursor = (g.w.cursor + n - 1) % n;
      if (rep & PAD_BUTTON_DOWN) g.w.cursor = (g.w.cursor + 1) % n;
      if (g.w.cursor != before) sound = kSoundMove, g.why.clear();
      const NR& r = sRows[static_cast<size_t>(g.w.cursor)];
      const bool left = (rep & PAD_BUTTON_LEFT) != 0, right = (rep & PAD_BUTTON_RIGHT) != 0, a = (pressed & PAD_BUTTON_A) != 0;
      if (r.start && a) {
        Enter(kSummary);
        g.summaryOnChange = false;
        sound = kSoundChoose;
      } else if (r.grey && (left || right || a)) {
        sound = 4;
      } else if (r.to >= 0 && a) {
        Enter(r.to);
        sound = kSoundChoose;
      } else if (a && !r.choices.empty()) {
        box::Start(r, kTop + kPitch * (g.w.cursor - g.w.first) + 4);
        sound = kSoundChoose;
      } else if ((left || right || a) && r.act) {
        g.why.clear();
        const int ev = r.act(left, right, a);
        RowLog(r, a ? "A" : left ? "left" : "right");
        sound = ev != 0 ? ev : kSoundMove;
      }
      if (pressed & (PAD_BUTTON_X | PAD_BUTTON_Y) && g.w.page == kSources && !r.grey) {
        std::vector<std::string> list = s.choice.looks.sources;
        const std::string id = rp::SourceRows()[static_cast<size_t>(g.w.cursor)];
        auto it = std::find(list.begin(), list.end(), id);
        if ((pressed & PAD_BUTTON_X) && it != list.end() && it != list.begin()) std::iter_swap(it, it - 1), g.w.cursor--, sound = kSoundMove;
        else if ((pressed & PAD_BUTTON_Y) && it != list.end() && it + 1 != list.end()) std::iter_swap(it, it + 1), g.w.cursor++, sound = kSoundMove;
        s.choice.looks.sources = list;
      }
    }
  }
  if (sound == 4) pw::PlayGameSound(0x11);
  else if (sound != 0) PlayMenuSound(kTitleMenu, sound);
  Fill();
  return true;
}

bool Wanted() {
  if (const char* e = std::getenv("XD_NEWGAME_PAGE_OLD"); e != nullptr) return pw::Available() && std::strcmp(e, "1") != 0;
  return ::real::Wanted();
}

pw::Page MakePage() {
  pw::Page p;
  p.name = "new game setup";
  p.open = [] {
    pw::LoadDiscTexture(0x16BE);
    pw::LoadDiscTexture(0x16C1);
    ng::Open(nullptr);
    Build();
    pw::Data d;
    d.b0 = 0x02;
    d.b1 = 0;
    d.b2 = 2 << 5;
    pw::Register(kMenu, d, ::real::sItems);
    const State keepS = s;
    g = G();
    g.atOpen = keepS;
    const int match = PresetMatch();
    g.preset = match >= 0 ? match : s.defaults.fromLast || s.defaults.restarted ? kLastTime : kMyOwn;
    g.presetSig = SigOf();
    g.w = Where{kHome, static_cast<int>(RowsOf(kHome).size()) - 1, 0};
    if (s.defaults.restarted) Enter(kSummary);
    box::sOpen = false;
    menuOpenCustom(kMenu, 0, nullptr, 0, 0, 0);
    Fill();
    std::fprintf(stderr, "[new game page] open (start from: %s)\n", PresetName(g.preset));
  };
  p.tick = Tick;
  p.after = [] {
    s.back = g.quit;
    s.original = false;
    ng::Close(nullptr);
  };
  return p;
}

engine::rulesets::Looks sLooksBefore;
pw::Page MakeLooksPage() {
  pw::Page p;
  p.name = "playthrough looks";
  p.open = [] {
    std::set<uint32_t> loaded;
    for (int i = kOptBgTop; i <= kOptExitCursor; i++) {
      const pw::Item* g = pw::GameItem(kOpt, i);
      void* ms = g != nullptr && g->sprite != 0 ? menuSpriteBiosGetPtr(static_cast<u32>(g->sprite)) : nullptr;
      void* val = ms != nullptr ? menuSpriteBiosGetValPtr(ms) : nullptr;
      uint32_t tex = 0;
      if (val != nullptr) std::memcpy(&tex, static_cast<uint8_t*>(val) + 8, 4);
      if (tex >> 16 != 0 && loaded.insert(tex >> 16).second) pw::LoadDiscTexture(tex >> 16);
    }
    pw::LoadDiscTexture(0x16BE);
    pw::LoadDiscTexture(0x16C1);
    s = State{};
    s.choice = xd::pt::CurrentChoice();
    sLooksBefore = s.choice.looks;
    rp::vCur = 0;
    rp::sInGame = true;
    Build();
    pw::Data d;
    d.b0 = 0x02;
    d.b1 = 0;
    d.b2 = 2 << 5;
    pw::Register(kMenu, d, ::real::sItems);
    g = G();
    g.looksOnly = true;
    g.w = Where{kLooks, 0, 0};
    box::sOpen = false;
    menuOpenCustom(kMenu, 0, nullptr, 0, 0, 0);
    Fill();
    std::fprintf(stderr, "[looks] the playthrough's looks page opens (now: %s)\n", xd::rulesets::RankedText(s.choice.looks, false).c_str());
  };
  p.tick = Tick;
  p.after = [] {
    rp::sInGame = false;
    g.looksOnly = false;
    const engine::rulesets::Looks now = s.choice.looks;
    if (now.sources == sLooksBefore.sources && now.overrides == sLooksBefore.overrides) return;
    std::string error;
    if (!xd::pt::ChangeLooks(now.sources, now.overrides, error)) {
      PortXD_ShowNote(Fmt(Tr("The looks could not be changed: %s"), error.c_str()), 5.f);
      return;
    }
    if (xd::pt::LooksNeedRestart()) PortXD_ShowNote(Tr("Looks kept. The pictures change the next time the game starts (a soft reset or CONTINUE)."), 6.f);
  };
  return p;
}

}

bool OpenPlaythroughLooks() {
  if (nr::Wanted() && xd::portwin::OpenPageAfter(nr::MakeLooksPage())) return true;
  return PortMenu_OpenAfter(&kLooksPage);
}
