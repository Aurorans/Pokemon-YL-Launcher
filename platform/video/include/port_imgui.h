#pragma once

struct ImDrawList;

namespace port_imgui {

bool FrameOpen();
ImDrawList* Foreground();
ImDrawList* Background();

}
