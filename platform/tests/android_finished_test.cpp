#include <port_android_convert.h>

#include <cstdio>
#include <string>

static int sFails = 0;
static void Check(bool ok, const std::string& what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
  if (!ok) sFails++;
}

int main() {
  int code = -99;
  Check(portandroid::ParseFinishedCode("0\n", code) && code == 0, "\"0\\n\" = 0");
  Check(portandroid::ParseFinishedCode("2\n", code) && code == 2, "\"2\\n\" = 2 (some pictures failed)");
  Check(portandroid::ParseFinishedCode("3\r\n", code) && code == 3, "\"3\\r\\n\" = 3");
  Check(portandroid::ParseFinishedCode(" -1 ", code) && code == -1, "\" -1 \" = -1");
  code = -99;
  Check(!portandroid::ParseFinishedCode("", code) && code == -99, "empty: incomplete");
  Check(!portandroid::ParseFinishedCode("\n", code), "only a line end: incomplete");
  Check(!portandroid::ParseFinishedCode("2x\n", code), "\"2x\": unreadable");
  Check(!portandroid::ParseFinishedCode("abc", code), "\"abc\": unreadable");
  Check(!portandroid::ParseFinishedCode("99999999999", code), "out of range: unreadable");
  std::printf(sFails == 0 ? "android_finished_test: all passed\n" : "android_finished_test: %d FAILED\n", sFails);
  return sFails == 0 ? 0 : 1;
}
