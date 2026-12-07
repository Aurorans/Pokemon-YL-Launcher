#include "../src/xd_move_targets.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace {
int sFailed = 0;
void Check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    sFailed++;
  }
}
std::string Read(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
}

int main(int argc, char** argv) {
  using namespace xd::movetargets;
  if (argc >= 4 && std::string(argv[1]) == "--patch") {
    std::string text = Read(argv[2]);
    const bool g57 = argc >= 5 && std::string(argv[4]) == "--gen57";
    const int n = PatchPackMoves(text, g57);
    std::ofstream(argv[3], std::ios::binary) << text;
    std::printf("%d field(s) changed\n", n);
    return 0;
  }
  {
    std::string t = "{\n \"add\": {\"moves\": {\n  \"Aura Sphere\": {\n   \"copy\": \"SWIFT\",\n   \"rangeId\": 4,\n   \"text\": {\"name\": \"AURA SPHERE\", \"rangeId\": 9}\n  },\n"
                    "  \"Mud Bomb\": {\n   \"copy\": \"MUDDY WATER\",\n   \"pp\": 10\n  }\n }}}";
    Check(SetField(t, "Aura Sphere", "rangeId", 0) == 1, "replace reports a change");
    Check(t.find("\"rangeId\": 0,") != std::string::npos, "replaced value");
    Check(t.find("\"rangeId\": 9") != std::string::npos, "the nested rangeId is not touched");
    Check(SetField(t, "Aura Sphere", "rangeId", 0) == 0, "second time: nothing to change");
    Check(SetField(t, "Mud Bomb", "rangeId", 0) == 1, "insert reports a change");
    const size_t mud = t.find("\"Mud Bomb\"");
    Check(mud != std::string::npos && t.find("\"rangeId\": 0,", mud) != std::string::npos, "inserted into the right entry");
    Check(SetField(t, "Nothing", "rangeId", 0) == 0, "no such entry");
    Check(SetField(t, "SWIFT", "rangeId", 3) == 0, "a name that is only a value is no entry");
  }
  {
    std::string t = "{\"Sticky Web\": {\"copy\": \"Splash\", \"rangeId\": 5}}";
    Check(SetField(t, "Sticky Web", "rangeId", 7) == 1 && t == "{\"Sticky Web\": {\"copy\": \"Splash\", \"rangeId\": 7}}", "last field replaced");
    std::string u = "{\"Chatter\": {\"copy\": \"Psybeam\", \"bouon\": 0, \"avg\": 100}}";
    Check(SetField(u, "Chatter", "bouon", 1) == 1 && u == "{\"Chatter\": {\"copy\": \"Psybeam\", \"bouon\": 1, \"avg\": 100}}", "middle field replaced");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\"Aura Sphere\": {\"copy\": \"SWIFT\"}, \"Dark Void\": {\"copy\": \"SING\", \"bouon\": 1}, \"Pound2\": {}}}}";
    Check(PatchPackMoves(t, false) == 3, "Aura Sphere range, Dark Void range and sound");
    Check(t.find("\"rangeId\": 0") != std::string::npos && t.find("\"rangeId\": 4") != std::string::npos, "Aura Sphere 0, Dark Void 4");
    Check(PatchPackMoves(t, false) == 0, "idempotent");
    Check(PatchPackMoves(t, true) == 0, "the Gen 5-7 table does not know these");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\"Roost\": {\"rangeId\": 0}, \"Trick Room\": {\"rangeId\": 0}, \"Stealth Rock\": {\"rangeId\": 0}, \"Heal Block\": {\"rangeId\": 0},"
                    " \"Metal Burst\": {\"rangeId\": 0, \"mamoru\": 1}, \"Feint\": {\"oumugaesi\": 1}, \"Chatter\": {\"oumugaesi\": 1}}}}";
    PatchPackMoves(t, false);
    Check(t.find("\"Roost\": {\"rangeId\": 5") != std::string::npos && t.find("\"Trick Room\": {\"rangeId\": 5") != std::string::npos, "Roost, Trick Room: the user");
    Check(t.find("\"Stealth Rock\": {\"rangeId\": 7") != std::string::npos && t.find("\"Heal Block\": {\"rangeId\": 4") != std::string::npos, "Stealth Rock 7, Heal Block 4");
    Check(t.find("\"oumugaesi\": 1") == std::string::npos, "Feint and Chatter: Mirror Move cannot copy them");
    Check(t.find("\"mamoru\": 0") != std::string::npos, "Metal Burst: Protect does not stop it");
    Check(PatchPackMoves(t, false) == 0, "idempotent");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\n \"Play Nice\": {\"copy\": \"Splash\", \"animation\": \"Screech\", \"text\": {\"name\": \"PLAY NICE\"}},\n"
                    " \"Baby-Doll Eyes\": {\"copy\": \"Splash\", \"animation\": \"Screech\"},\n \"Noble Roar\": {\"copy\": \"Splash\", \"animation\": \"Screech\"},\n"
                    " \"Confide\": {\"copy\": \"Splash\", \"animation\": \"Growl\"},\n \"Tearful Look\": {\"copy\": \"Splash\"}}}}";
    const std::string before = t;
    Check(PatchPackAnimations(t) == 2, "Play Nice and Baby-Doll Eyes changed");
    Check(t.find("\"Play Nice\": {\"copy\": \"Splash\", \"animation\": \"Charm\"") != std::string::npos, "Play Nice plays Charm");
    Check(t.find("\"Baby-Doll Eyes\": {\"copy\": \"Splash\", \"animation\": \"Charm\"}") != std::string::npos, "Baby-Doll Eyes plays Charm");
    Check(t.find("\"Noble Roar\": {\"copy\": \"Splash\", \"animation\": \"Screech\"}") != std::string::npos, "another move keeps Screech");
    Check(t.find("\"Confide\": {\"copy\": \"Splash\", \"animation\": \"Growl\"}") != std::string::npos, "a row that chose otherwise is left alone");
    Check(t.find("\"Tearful Look\": {\"copy\": \"Splash\"}") != std::string::npos, "a row without the field gets none");
    Check(t.size() == before.size() - 2 * (sizeof("Screech") - sizeof("Charm")), "only the two values changed");
    Check(PatchPackAnimations(t) == 0, "idempotent");
  }
  std::printf(sFailed == 0 ? "move_targets_test: all passed\n" : "move_targets_test: %d failed\n", sFailed);
  return sFailed == 0 ? 0 : 1;
}
