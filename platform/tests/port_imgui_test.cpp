#include <port_imgui.h>

#include <imgui.h>
#include <imgui_internal.h>

#include <cstdio>

namespace {
int sFailed = 0;
void check(bool ok, const char* what) {
  std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) sFailed++;
}
void draw(ImDrawList* dl) {
  dl->AddRectFilled(ImVec2(10, 10), ImVec2(100, 40), IM_COL32(0, 0, 0, 170), 4.f);
  dl->AddCircleFilled(ImVec2(50, 50), 12.f, IM_COL32(255, 255, 255, 255));
}
}

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  check(!port_imgui::FrameOpen(), "no context: no frame");
  draw(port_imgui::Foreground());
  check(true, "no context: drawing into Foreground() does not crash");

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(640, 480);
  unsigned char* pixels = nullptr;
  int w = 0, h = 0;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
  check(ImGui::GetCurrentContext()->CurrentWindow == nullptr, "a context, no frame yet: no current window (where ImGui's own call crashes)");
  check(!port_imgui::FrameOpen(), "a context, no frame yet: FrameOpen is false");
  ImDrawList* scratch = port_imgui::Foreground();
  draw(scratch);
  draw(port_imgui::Background());
  check(scratch != nullptr && scratch->VtxBuffer.Size > 0, "outside a frame: a scratch list takes the drawing");

  ImGui::NewFrame();
  check(port_imgui::FrameOpen(), "inside a frame: FrameOpen");
  check(port_imgui::Foreground() == ImGui::GetForegroundDrawList(), "inside a frame: ImGui's own foreground list");
  check(port_imgui::Background() == ImGui::GetBackgroundDrawList(), "inside a frame: ImGui's own background list");
  draw(port_imgui::Foreground());
  ImGui::Render();
  check(!port_imgui::FrameOpen(), "after Render: no frame");
  draw(port_imgui::Foreground());
  check(port_imgui::Foreground() != ImGui::GetForegroundDrawList(ImGui::GetMainViewport()), "after Render: not the list being shown");
  ImGui::DestroyContext();
  std::printf(sFailed == 0 ? "all passed\n" : "%d FAILED\n", sFailed);
  return sFailed == 0 ? 0 : 1;
}
