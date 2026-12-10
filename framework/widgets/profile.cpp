#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/fonts.h"
#include "headers/widgets.h"
#include "helpers/text/text.h"
#include "helpers/texture/avatar.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"

namespace widgets
{
    namespace
    {
        namespace pf = element::profile;

        ImU32 mix(ImU32 a, ImU32 b, float t)
        {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        float line_height(const ImFont *font)
        {
            return IM_ROUND(font->Ascent - font->Descent);
        }

        void row(ImDrawList *draw, ImFont *font, const ImVec2 &min, float width, const char *label, const char *value, ImU32 value_col)
        {
            const float y = min.y;
            draw->AddText(font, font->FontSize, ImVec2(min.x, y), ImGui::GetColorU32(color::slider_value), label);
            const float w = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, value).x;
            draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(min.x + width - w), y), ImGui::GetColorU32(value_col), value);
        }
    }

    void profile(bool *open)
    {
        ImGuiWindow *menu = ImGui::GetCurrentWindow();
        ImGuiStorage *storage = ImGui::GetStateStorage();
        const ImGuiID id = ImGui::GetID("##profile_card");
        if (!variables::menu_open) *open = false;

        const float dt = ImGui::GetIO().DeltaTime;
        float shown = storage->GetFloat(id, 0.0f);
        shown = ImClamp(shown + (*open ? dt / pf::open_duration : -dt / pf::close_duration), 0.0f, 1.0f);
        storage->SetFloat(id, shown);
        if (shown <= 0.0f) return;
        const float eased = *open ? 1.0f - (1.0f - shown) * (1.0f - shown) * (1.0f - shown) : shown * shown;
        const float slide = *open ? IM_ROUND(pf::slide * (1.0f - eased)) : 0.0f;

        namespace sb = element::sidebar;
        ImFont *heading = fonts::heading ? fonts::heading : ImGui::GetFont();
        ImFont *small = fonts::value ? fonts::value : ImGui::GetFont();
        ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
        const float row_h = line_height(font);
        const float avatar_bottom = menu->Pos.y + menu->Size.y - sb::padding_bottom;
        const ImVec2 size(pf::width, pf::padding * 2.0f + pf::avatar_size + pf::section_spacing * 2.0f + 1.0f + row_h * 2.0f + pf::row_spacing);
        const ImVec2 pos = ImTrunc(ImVec2(menu->Pos.x + sb::width + pf::spacing - slide, avatar_bottom - size.y));

        shadow(menu->DrawList, pos, pos + size, pf::rounding, pf::shadow_offset, pf::shadow_blur, pf::shadow_alpha * eased);
        ImGui::SetNextWindowPos(pos);
        ImGui::SetNextWindowSize(size);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * eased);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, pf::rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, pf::border);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, color::dropdown_background);
        ImGui::PushStyleColor(ImGuiCol_Border, color::dropdown_border);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | (*open ? 0 : ImGuiWindowFlags_NoInputs);
        ImGui::Begin("##profile", nullptr, flags);
        ImGuiWindow *card = ImGui::GetCurrentWindow();
        ImGui::BringWindowToDisplayFront(card);
        ImDrawList *draw = card->DrawList;

        const ImVec2 min = card->Pos + ImVec2(pf::padding, pf::padding);
        const float inner = size.x - pf::padding * 2.0f;

        const ImVec2 avatar_min = min;
        const ImVec2 avatar_max = avatar_min + ImVec2(pf::avatar_size, pf::avatar_size);
        draw->AddImageRounded(avatar::texture(), avatar_min, avatar_max, ImVec2(0, 0), ImVec2(1, 1), ImGui::GetColorU32(IM_COL32_WHITE), pf::avatar_size * 0.5f);
        draw->AddCircle(avatar_min + ImVec2(pf::avatar_size, pf::avatar_size) * 0.5f, pf::avatar_size * 0.5f + 1.0f, ImGui::GetColorU32(color::accent), 32, pf::ring);
        const ImVec2 dot = avatar_max - ImVec2(pf::status_size * 0.5f, pf::status_size * 0.5f);
        draw->AddCircleFilled(dot, pf::status_size * 0.5f + 1.5f, ImGui::GetColorU32(color::dropdown_background), 16);
        draw->AddCircleFilled(dot, pf::status_size * 0.5f, ImGui::GetColorU32(color::status_online), 16);

        const float text_x = avatar_max.x + pf::avatar_spacing;
        const float name_h = line_height(heading);
        const float name_top = IM_ROUND(min.y + (pf::avatar_size - name_h - pf::name_spacing - pf::role_height) * 0.5f);
        draw->AddText(heading, heading->FontSize, ImVec2(text_x, name_top), ImGui::GetColorU32(color::music_title), variables::profile_name);

        const float role_y = name_top + name_h + pf::name_spacing;
        const float role_w = small->CalcTextSizeA(small->FontSize, FLT_MAX, 0.0f, variables::watermark_role).x + pf::badge_padding * 2.0f;
        const ImVec2 badge_min(text_x, role_y);
        const ImVec2 badge_max = badge_min + ImVec2(IM_TRUNC(role_w), pf::role_height);
        draw->AddRectFilled(badge_min, badge_max, ImGui::GetColorU32(mix(color::dropdown_background, color::accent, 0.16f)), pf::badge_rounding);
        draw->AddText(small, small->FontSize, ImVec2(badge_min.x + pf::badge_padding, text::centered_y(small, badge_min.y, pf::role_height)), ImGui::GetColorU32(color::accent), variables::watermark_role);

        const float divider_y = IM_TRUNC(min.y + pf::avatar_size + pf::section_spacing);
        draw->AddRectFilled(ImVec2(min.x, divider_y), ImVec2(min.x + inner, divider_y + 1.0f), ImGui::GetColorU32(color::child_divider));

        ImVec2 cursor(min.x, divider_y + 1.0f + pf::section_spacing);
        row(draw, font, cursor, inner, "user", variables::profile_name, color::text);
        cursor.y += row_h + pf::row_spacing;
        row(draw, font, cursor, inner, "expiry date", variables::profile_expiry, color::subtab_active);

        const bool hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        ImGui::End();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(5);

        const ImVec2 avatar_center(menu->Pos.x + sb::width * 0.5f, avatar_bottom - sb::avatar_size * 0.5f);
        const bool on_avatar = ImLengthSqr(ImGui::GetIO().MousePos - avatar_center) <= sb::avatar_size * sb::avatar_size * 0.25f;
        if (*open && !hovered && !on_avatar && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))) *open = false;
        if (*open && variables::capturing_keybind == 0 && variables::open_picker == 0 && variables::open_dropdown == 0 && variables::escape_frame != ImGui::GetFrameCount() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            *open = false;
            variables::escape_frame = ImGui::GetFrameCount();
        }
    }
}
