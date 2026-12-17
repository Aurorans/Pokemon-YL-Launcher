#include "xd_script_effects.h"

#include <mods.h>

#include <cctype>
#include <cstring>
#include <map>
#include <set>
#include <string>

namespace xd::scripteffects {

namespace em = engine::mods;
using Effect = em::ScriptEffect;

namespace {

const std::map<std::string, Effect>& Functions() {
  static const std::map<std::string, Effect> table = {
      {"flag", Effect::LooksOnly}, {"party", Effect::LooksOnly}, {"position", Effect::LooksOnly}, {"room", Effect::LooksOnly},
      {"in_zone", Effect::LooksOnly}, {"have_item", Effect::LooksOnly}, {"species_info", Effect::LooksOnly}, {"move_info", Effect::LooksOnly}, {"species_moves", Effect::LooksOnly},
      {"mail_received", Effect::LooksOnly}, {"shadow_species", Effect::LooksOnly}, {"shadow_moves", Effect::LooksOnly}, {"shiny_odds", Effect::LooksOnly}, {"button_label", Effect::LooksOnly},
      {"money", Effect::LooksOnly}, {"battle_id", Effect::LooksOnly}, {"battle_result", Effect::LooksOnly}, {"place_name", Effect::LooksOnly},
      {"field_in_view", Effect::LooksOnly}, {"triggered_by", Effect::LooksOnly}, {"mod_choice", Effect::LooksOnly}, {"notice", Effect::LooksOnly}, {"fill", Effect::LooksOnly},
      {"message_text", Effect::LooksOnly}, {"message_number", Effect::LooksOnly}, {"message_species", Effect::LooksOnly},
      {"message_move", Effect::LooksOnly}, {"message_item", Effect::LooksOnly}, {"saved_version", Effect::LooksOnly},
      {"play_cry", Effect::LooksOnly},
      {"random_int", Effect::LooksOnly},
      {"value_get", Effect::LooksOnly}, {"value_set", Effect::LooksOnly}, {"value_add", Effect::LooksOnly},
      {"follower_get", Effect::LooksOnly}, {"follower_set", Effect::LooksOnly}, {"follower_clear", Effect::LooksOnly},
      {"battle_partner", Effect::LooksOnly},
      {"give_item", Effect::Place}, {"give_pokemon", Effect::Place}, {"give_shadow_pokemon", Effect::Place}, {"set_flag", Effect::Place},
      {"send_mail", Effect::Place}, {"pay", Effect::Place}, {"currency_get", Effect::Place}, {"currency_add", Effect::Place},
      {"currency_spend", Effect::Place}, {"define_currency", Effect::Place}, {"start_battle", Effect::Place}, {"wild_battle", Effect::Place},
      {"safari_battle", Effect::Place}, {"safari_result", Effect::Place}, {"lend_team", Effect::Place}, {"set_trainer_team", Effect::Place}, {"edit_foe_member", Effect::World}, {"model_looks", Effect::LooksOnly},
      {"save_game", Effect::Place}, {"field_pokemon", Effect::Place}, {"field_pokemon_hide", Effect::Place}, {"field_pokemon_clear", Effect::Place},
      {"field_walk", Effect::Place}, {"mod_page", Effect::Place}, {"mod_pick", Effect::Place}, {"mod_shop", Effect::Place},
      {"add_menu_entry", Effect::Place}, {"story_function", Effect::Place}, {"enter_room", Effect::Place},
      {"minigame", Effect::Place}, {"minigame_result", Effect::LooksOnly}, {"mg_rect", Effect::LooksOnly}, {"mg_image", Effect::LooksOnly},
      {"mg_image_size", Effect::LooksOnly}, {"mg_text", Effect::LooksOnly}, {"mg_text_center", Effect::LooksOnly}, {"mg_window", Effect::LooksOnly},
      {"mg_button", Effect::LooksOnly}, {"mg_sound", Effect::LooksOnly}, {"mg_menu_sound", Effect::LooksOnly}, {"mg_cue", Effect::LooksOnly}, {"mg_end", Effect::LooksOnly},
      {"player2_enable", Effect::World}, {"player2_disable", Effect::World}, {"player2_get", Effect::World}, {"player2_to_player1", Effect::World},
      {"battle_rules", Effect::World}, {"battle_tables", Effect::World},
      {"on_room_ready", Effect::LooksOnly}, {"on_step", Effect::LooksOnly}, {"on_battle_start", Effect::LooksOnly}, {"on_battle_end", Effect::LooksOnly},
      {"on_flag_changed", Effect::LooksOnly}, {"on_money_changed", Effect::LooksOnly}, {"on_pokemon_caught", Effect::LooksOnly},
      {"on_menu_open", Effect::LooksOnly}, {"on_replay_kept", Effect::LooksOnly}, {"on_input_changed", Effect::LooksOnly}, {"on_foe_team", Effect::World},
      {"on_item_use", Effect::World},
  };
  return table;
}

Effect HookEffect(const std::string& hook) {
  static const std::set<std::string> tell = {"field.room_ready", "field.battle_start", "field.battle_end", "field.step", "field.flag_changed",
                                             "field.money_changed", "field.pokemon_caught", "field.menu_open", "field.replay_kept", "input.device_changed"};
  return tell.count(hook) != 0 ? Effect::LooksOnly : Effect::World;
}

std::string Code(const std::string& text) {
  std::string out(text.size(), ' ');
  size_t i = 0;
  const size_t n = text.size();
  const auto longBracket = [&](size_t at, size_t& level) {
    size_t p = at + 1;
    level = 0;
    while (p < n && text[p] == '=') p++, level++;
    return p < n && text[p] == '[';
  };
  const auto skipLong = [&](size_t at, size_t level) {
    const std::string close = "]" + std::string(level, '=') + "]";
    const size_t e = text.find(close, at);
    return e == std::string::npos ? n : e + close.size();
  };
  while (i < n) {
    const char c = text[i];
    if (c == '-' && i + 1 < n && text[i + 1] == '-') {
      size_t level = 0;
      if (i + 2 < n && text[i + 2] == '[' && longBracket(i + 2, level)) {
        i = skipLong(i + 2, level);
      } else {
        while (i < n && text[i] != '\n') i++;
      }
      continue;
    }
    if (c == '"' || c == '\'') {
      out[i] = c;
      size_t p = i + 1;
      while (p < n && text[p] != c && text[p] != '\n') p += text[p] == '\\' ? 2 : 1;
      if (p < n) out[p] = text[p];
      i = p < n ? p + 1 : n;
      continue;
    }
    if (c == '[') {
      size_t level = 0;
      if (longBracket(i, level)) {
        i = skipLong(i, level);
        continue;
      }
    }
    out[i] = c;
    i++;
  }
  return out;
}

bool IdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }
bool IdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

}

em::ScriptVerdict Judge(const std::string&, const std::string& text) {
  em::ScriptVerdict verdict;
  verdict.effect = Effect::LooksOnly;
  const auto raise = [&](Effect e, const std::string& why) {
    if (static_cast<int>(e) > static_cast<int>(verdict.effect)) {
      verdict.effect = e;
      verdict.why = why;
    } else if (e == Effect::World && verdict.effect == Effect::World && verdict.why.empty()) {
      verdict.why = why;
    }
  };
  for (size_t at = text.find("on("); at != std::string::npos; at = text.find("on(", at + 3)) {
    if (at > 0 && (IdentChar(text[at - 1]) || text[at - 1] == '.' || text[at - 1] == ':')) continue;
    size_t p = at + 3;
    while (p < text.size() && std::isspace(static_cast<unsigned char>(text[p]))) p++;
    if (p >= text.size() || (text[p] != '"' && text[p] != '\'')) {
      raise(Effect::World, "it listens to a hook whose name it builds itself");
      continue;
    }
    const char quote = text[p];
    const size_t e = text.find(quote, p + 1);
    if (e == std::string::npos) continue;
    const std::string hook = text.substr(p + 1, e - p - 1);
    const Effect eff = HookEffect(hook);
    if (eff == Effect::World) raise(Effect::World, "it hooks " + hook);
  }
  const std::string code = Code(text);
  const auto& functions = Functions();
  static const char* const indirect[] = {"_G", "_ENV", "getfenv", "setfenv", "loadstring", "load", "rawget", "rawset", "getmetatable", "setmetatable", "require"};
  for (size_t i = 0; i < code.size();) {
    if (!IdentStart(code[i])) {
      i++;
      continue;
    }
    size_t e = i;
    while (e < code.size() && IdentChar(code[e])) e++;
    const std::string word = code.substr(i, e - i);
    const bool member = i > 0 && (code[i - 1] == '.' || code[i - 1] == ':') && !(i > 1 && code[i - 2] == '.');
    size_t after = e;
    while (after < code.size() && (code[after] == ' ' || code[after] == '\t')) after++;
    const bool call = after < code.size() && (code[after] == '(' || code[after] == '"' || code[after] == '\'' || code[after] == '{');
    if (!member) {
      for (const char* name : indirect) {
        if (word == name && (call || word == "_G" || word == "_ENV")) raise(Effect::World, "it reaches the script functions by a name it builds (" + word + ")");
      }
      const auto f = functions.find(word);
      if (f != functions.end()) {
        if (f->second == Effect::World) raise(Effect::World, "it calls " + word + "()");
        else raise(f->second, "");
      }
    }
    i = e;
  }
  if (verdict.effect != Effect::World) verdict.why.clear();
  return verdict;
}

void Install() {
  em::SetScriptJudge(Judge);
  em::SetPlaceTables({"floors", "flags", "mails", "battles", "fight_floor_data", "trainers", "peopleInfoData"});
  em::SetLooksOnlyColumns({{"peopleInfoData", {"neckIndex, chestIndex, unk3", "speakParts, blinkParts, unk33"}}});
}

}
