#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "helpers/texture/avatar.h"
#include "helpers/texture/tab_icons.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"

namespace
{
    using tab_icons::icon_t;

    struct tab_entry
    {
            icon_t icon;
            int tab;
    };

    constexpr tab_entry primary_tabs[] = {
        {icon_t::crosshair, variables::tab_aim},
        {icon_t::eye, variables::tab_visuals},
        {icon_t::sparkles, variables::tab_misc},
        {icon_t::user, variables::tab_players},
    };
    constexpr tab_entry settings_tab{icon_t::sliders, variables::tab_settings};

    ImU32 mix(ImU32 a, ImU32 b, float t)
    {
        return ImGui::GetColorU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
    }

    float approach(float value, float target, float speed)
    {
        value = ImLerp(value, target, ImMin(1.0f, ImGui::GetIO().DeltaTime * speed));
        return ImAbs(value - target) < 0.001f ? target : value;
    }

    void tab_button(const tab_entry &entry, const ImVec2 &pos, int *tab)
    {
        using namespace element::sidebar;
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        const float size = element::icon::size;
        const ImGuiID id = window->GetID(static_cast<int>(entry.icon) + 1);
        const ImRect bb(pos - ImVec2(hit_padding, hit_padding), pos + ImVec2(size + hit_padding, size + hit_padding));
        if (!ImGui::ItemAdd(bb, id)) return;

        bool hovered, held;
        if (ImGui::ButtonBehavior(bb, id, &hovered, &held)) *tab = entry.tab;
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        ImGuiStorage *storage = ImGui::GetStateStorage();
        const bool selected = *tab == entry.tab;
        const float active = approach(storage->GetFloat(id + 1, selected ? 1.0f : 0.0f), selected ? 1.0f : 0.0f, animation_speed);
        const float hover = approach(storage->GetFloat(id + 2, 0.0f), hovered ? 1.0f : 0.0f, animation_speed);
        storage->SetFloat(id + 1, active);
        storage->SetFloat(id + 2, hover);

        const ImU32 base = mix(color::icon_idle, color::icon_hovered, hover);
        if (active <= 0.0f)
        {
            tab_icons::draw(window->DrawList, entry.icon, pos, base);
            return;
        }
        const float offset = static_cast<float>(ImGui::GetTime()) * gradient_speed;
        const tab_icons::gradient_t gradient{color::icon_gradient_top, color::icon_gradient_middle, color::icon_gradient_bottom, gradient_middle, offset, base, active};
        tab_icons::draw_gradient(window->DrawList, entry.icon, pos, gradient);
    }
}

namespace widgets
{
    void sidebar(int *tab)
    {
        using namespace element::sidebar;
        const ImVec2 pos = ImGui::GetWindowPos();
        const float height = ImGui::GetWindowHeight();
        ImDrawList *draw = ImGui::GetWindowDrawList();

        draw->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), color::sidebar_background, element::window::rounding, ImDrawFlags_RoundCornersLeft);
        draw->AddRectFilled(ImVec2(pos.x + width - separator, pos.y), ImVec2(pos.x + width, pos.y + height), color::accent);

        ImGui::PushID("##sidebar");
        const float icon = element::icon::size;
        const float icon_x = ImTrunc(pos.x + (width - icon) * 0.5f);
        float y = pos.y + padding_top;
        for (const tab_entry &entry : primary_tabs)
        {
            tab_button(entry, ImVec2(icon_x, y), tab);
            y += icon + primary_spacing;
        }

        const float avatar_y = pos.y + height - padding_bottom - avatar_size;
        tab_button(settings_tab, ImVec2(icon_x, avatar_y - footer_spacing - icon), tab);

        const ImVec2 avatar_min(ImTrunc(pos.x + (width - avatar_size) * 0.5f), avatar_y);
        const ImRect avatar_rect(avatar_min, avatar_min + ImVec2(avatar_size, avatar_size));
        const ImGuiID avatar_id = ImGui::GetID("##avatar");
        bool hovered = false, held = false;
        if (ImGui::ItemAdd(avatar_rect, avatar_id) && ImGui::ButtonBehavior(avatar_rect, avatar_id, &hovered, &held)) variables::profile_open = !variables::profile_open;
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGuiStorage *storage = ImGui::GetStateStorage();
        const float ring = approach(storage->GetFloat(avatar_id, 0.0f), hovered || variables::profile_open ? 1.0f : 0.0f, animation_speed);
        storage->SetFloat(avatar_id, ring);
        draw->AddImageRounded(avatar::texture(), avatar_rect.Min, avatar_rect.Max, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, avatar_size * 0.5f);
        if (ring > 0.0f)
        {
            ImVec4 ring_col = ImGui::ColorConvertU32ToFloat4(color::accent);
            ring_col.w *= ring;
            draw->AddCircle(avatar_rect.GetCenter(), avatar_size * 0.5f + element::profile::avatar_hover_ring, ImGui::GetColorU32(ring_col), 32, element::profile::ring);
        }
        ImGui::PopID();
    }
}
