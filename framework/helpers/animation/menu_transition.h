#pragma once
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/element.h"
#include <unordered_set>

namespace animation
{
    inline std::unordered_set<ImDrawList *> menu_lists;
    inline float menu_alpha = 1.0f;
    inline float menu_scale = 1.0f;
    inline ImVec2 menu_center{};

    struct menu_transition
    {
            bool open = true;
            float progress = 1.0f;
            float from = 1.0f;
            double changed = -100.0;

            void update(bool target)
            {
                namespace mt = element::menu_transition;
                if (target != open)
                {
                    from = progress;
                    open = target;
                    changed = ImGui::GetTime();
                    if (!open) ImGui::ClearActiveID();
                }
                const float duration = open ? mt::open_duration : mt::close_duration;
                const float t = ImClamp(static_cast<float>((ImGui::GetTime() - changed) / duration), 0.0f, 1.0f);
                const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
                progress = t >= 1.0f ? (open ? 1.0f : 0.0f) : ImLerp(from, open ? 1.0f : 0.0f, eased);
                menu_lists.clear();
            }

            bool visible() const { return open || progress > 0.0f; }
            bool interactive() const { return open && progress >= 1.0f; }
            float scale() const { return ImLerp(element::menu_transition::hidden_scale, 1.0f, progress); }

            void apply(ImGuiWindow *root) const
            {
                if (!root || progress >= 1.0f) return;
                menu_alpha = ImSaturate(progress);
                menu_scale = scale();
                menu_center = root->Pos + root->Size * 0.5f;
                for (ImGuiWindow *window : GImGui->Windows)
                {
                    if (window->LastFrameActive != ImGui::GetFrameCount()) continue;
                    ImGuiWindow *ancestor = window;
                    while (ancestor && ancestor != root) ancestor = ancestor->ParentWindowInBeginStack;
                    if (ancestor) menu_lists.insert(window->DrawList);
                }
            }
    };
}
