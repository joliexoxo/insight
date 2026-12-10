#pragma once
#include "imgui/imgui.h"

namespace overlay
{
    ImVec2 place(ImGuiID id, float *x, float *y, const ImVec2 &size, const ImVec2 &fallback, bool active, const ImVec2 &exclude_min = ImVec2(0, 0), const ImVec2 &exclude_max = ImVec2(0, 0));
}
