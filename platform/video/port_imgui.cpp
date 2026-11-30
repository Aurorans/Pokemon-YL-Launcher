#include "port_imgui.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace port_imgui {

bool FrameOpen() {
  const ImGuiContext* c = ImGui::GetCurrentContext();
  return c != nullptr && c->WithinFrameScope && c->CurrentWindow != nullptr && c->Viewports.Size != 0;
}

namespace {

ImDrawList* Scratch() {
  static ImDrawListSharedData* sOwnData = nullptr;
  static ImDrawList* sList = nullptr;
  static ImDrawListSharedData* sListData = nullptr;
  const bool context = ImGui::GetCurrentContext() != nullptr;
  ImDrawListSharedData* data = nullptr;
  if (context && ImGui::GetCurrentContext()->FrameCount > 0) {
    data = ImGui::GetDrawListSharedData();
  } else {
    if (sOwnData == nullptr) {
      sOwnData = IM_NEW(ImDrawListSharedData)();
      sOwnData->SetCircleTessellationMaxError(0.30f);
      sOwnData->CurveTessellationTol = 1.25f;
    }
    data = sOwnData;
  }
  if (sList == nullptr || sListData != data) {
    if (sList != nullptr) IM_DELETE(sList);
    sList = IM_NEW(ImDrawList)(data);
    sListData = data;
  }
  sList->_ResetForNewFrame();
  sList->PushTextureID(context ? ImGui::GetIO().Fonts->TexID : ImTextureID{});
  sList->PushClipRect(ImVec2(-1e6f, -1e6f), ImVec2(1e6f, 1e6f), false);
  return sList;
}

}

ImDrawList* Foreground() { return FrameOpen() ? ImGui::GetForegroundDrawList() : Scratch(); }
ImDrawList* Background() { return FrameOpen() ? ImGui::GetBackgroundDrawList() : Scratch(); }

}
