#define IMGUI_DEFINE_MATH_OPERATORS
#include "helpers/overlay/drag.h"
#include "imgui/imgui_internal.h"

namespace overlay
{
    namespace
    {
        ImGuiID dragging = 0;
        ImVec2 grab;
    }

    ImVec2 place(ImGuiID id, float *x, float *y, const ImVec2 &size, const ImVec2 &fallback, bool active, const ImVec2 &exclude_min, const ImVec2 &exclude_max)
    {
        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        if (*x < 0.0f) *x = fallback.x;
        if (*y < 0.0f) *y = fallback.y;
        *x = ImClamp(*x, 0.0f, ImMax(0.0f, viewport->Size.x - size.x));
        *y = ImClamp(*y, 0.0f, ImMax(0.0f, viewport->Size.y - size.y));
        const ImVec2 base = viewport->Pos + ImVec2(*x, *y);

        const ImGuiIO &io = ImGui::GetIO();
        const bool hovered = active && !io.WantCaptureMouse && ImGui::IsMouseHoveringRect(base, base + size, false);
        const bool excluded = exclude_max.x > exclude_min.x && ImGui::IsMouseHoveringRect(base + exclude_min, base + exclude_max, false);
        if (dragging == 0 && hovered && !excluded && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            dragging = id;
            grab = io.MousePos - base;
        }
        if (dragging == id && !io.MouseDown[ImGuiMouseButton_Left]) dragging = 0;
        if (dragging == id)
        {
            *x = ImClamp(io.MousePos.x - grab.x - viewport->Pos.x, 0.0f, ImMax(0.0f, viewport->Size.x - size.x));
            *y = ImClamp(io.MousePos.y - grab.y - viewport->Pos.y, 0.0f, ImMax(0.0f, viewport->Size.y - size.y));
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        }
        return viewport->Pos + ImVec2(*x, *y);
    }
}
