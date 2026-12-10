#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "headers/fonts.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include <cstdio>

namespace widgets
{
    namespace
    {
        namespace ce = element::color_edit;

        template <typename fn_t>
        void shade(ImDrawList *draw, int vtx_start, fn_t &&fn)
        {
            const float alpha = ImGui::GetStyle().Alpha;
            for (int i = vtx_start; i < draw->VtxBuffer.Size; ++i)
            {
                ImDrawVert &vtx = draw->VtxBuffer[i];
                ImVec4 c = fn(vtx.pos);
                c.w *= alpha * static_cast<float>((vtx.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
                vtx.col = ImGui::ColorConvertFloat4ToU32(c);
            }
        }

        template <typename fn_t>
        void gradient_rect(ImDrawList *draw, const ImVec2 &min, const ImVec2 &max, float r, ImDrawFlags flags, fn_t &&fn)
        {
            const int start = draw->VtxBuffer.Size;
            draw->AddRectFilled(min, max, IM_COL32_WHITE, r, flags);
            shade(draw, start, fn);
        }

        ImVec4 hue_rgb(float h)
        {
            ImVec4 c(0, 0, 0, 1);
            ImGui::ColorConvertHSVtoRGB(ImClamp(h, 0.0f, 0.9999f), 1.0f, 1.0f, c.x, c.y, c.z);
            return c;
        }

        float animate(ImGuiStorage *storage, ImGuiID key, float target, float speed)
        {
            float value = storage->GetFloat(key, target);
            value = ImLerp(value, target, ImMin(1.0f, ImGui::GetIO().DeltaTime * speed));
            if (ImFabs(value - target) < 0.001f) value = target;
            storage->SetFloat(key, value);
            return value;
        }

        bool drag_region(const char *str_id, const ImRect &rect, ImVec2 *t)
        {
            const ImGuiID id = ImGui::GetID(str_id);
            if (!ImGui::ItemAdd(rect, id)) return false;
            bool hovered = false, held = false;
            ImGui::ButtonBehavior(rect, id, &hovered, &held, ImGuiButtonFlags_PressedOnClick);
            if (!held) return false;
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            *t = ImVec2(ImSaturate((mouse.x - rect.Min.x) / rect.GetWidth()), ImSaturate((mouse.y - rect.Min.y) / rect.GetHeight()));
            return true;
        }

        bool picker(ImGuiID id, float color[4])
        {
            ImGuiWindow *window = ImGui::GetCurrentWindow();
            ImDrawList *draw = window->DrawList;
            ImGuiStorage *storage = ImGui::GetStateStorage();
            const ImU32 bg = ImGui::GetColorU32(color::dropdown_background);
            float h = storage->GetFloat(id + 10, -1.0f), s, v;
            float hh, ss, vv;
            ImGui::ColorConvertRGBtoHSV(color[0], color[1], color[2], hh, ss, vv);
            if (h < 0.0f || (ss > 0.0f && vv > 0.0f)) h = hh;
            s = ss;
            v = vv;
            if (storage->GetFloat(id + 13, -1.0f) >= 0.0f && (ss == 0.0f || vv == 0.0f)) s = storage->GetFloat(id + 11, s);

            const ImVec2 pos = window->DC.CursorPos;
            const ImRect sv(pos, pos + ImVec2(ce::picker_size, ce::picker_size));
            const ImRect alp(ImVec2(sv.Max.x + ce::bar_spacing, sv.Min.y), ImVec2(sv.Max.x + ce::bar_spacing + ce::bar_width, sv.Max.y));
            const ImRect hue(ImVec2(sv.Min.x, sv.Max.y + ce::bar_spacing), ImVec2(alp.Max.x, sv.Max.y + ce::bar_spacing + ce::bar_width));
            ImGui::ItemSize(ImRect(pos, hue.Max));

            bool changed = false;
            ImVec2 t;
            if (drag_region("##sv", sv, &t)) { s = t.x; v = 1.0f - t.y; changed = true; }
            if (drag_region("##hue", hue, &t)) { h = ImMin(t.x, 0.9999f); changed = true; }
            if (drag_region("##alpha", alp, &t)) { color[3] = 1.0f - t.y; changed = true; }
            if (changed) ImGui::ColorConvertHSVtoRGB(h, s, v, color[0], color[1], color[2]);
            storage->SetFloat(id + 10, h);
            storage->SetFloat(id + 11, s);
            storage->SetFloat(id + 13, 1.0f);

            const float r = ce::picker_rounding;

            const ImVec4 hue_col = hue_rgb(h);
            gradient_rect(draw, sv.Min, sv.Max, r, 0, [&](const ImVec2 &p) { return ImLerp(ImVec4(1, 1, 1, 1), hue_col, ImSaturate((p.x - sv.Min.x) / sv.GetWidth())); });
            gradient_rect(draw, sv.Min, sv.Max, r, 0, [&](const ImVec2 &p) { return ImVec4(0, 0, 0, ImSaturate((p.y - sv.Min.y) / sv.GetHeight())); });
            draw->AddRect(sv.Min, sv.Max, ImGui::GetColorU32(color::dropdown_border), r);

            for (int i = 0; i < 6; ++i)
            {
                const float x0 = IM_TRUNC(hue.Min.x + hue.GetWidth() * i / 6.0f), x1 = i == 5 ? hue.Max.x : IM_TRUNC(hue.Min.x + hue.GetWidth() * (i + 1) / 6.0f) + 1.0f;
                const ImDrawFlags flags = i == 0 ? ImDrawFlags_RoundCornersLeft : i == 5 ? ImDrawFlags_RoundCornersRight : ImDrawFlags_RoundCornersNone;
                const ImVec4 c0 = hue_rgb(i / 6.0f), c1 = i == 5 ? ImVec4(1, 0, 0, 1) : hue_rgb((i + 1) / 6.0f);
                const float s0 = hue.Min.x + hue.GetWidth() * i / 6.0f, s1 = hue.Min.x + hue.GetWidth() * (i + 1) / 6.0f;
                gradient_rect(draw, ImVec2(x0, hue.Min.y), ImVec2(x1, hue.Max.y), r, flags, [&](const ImVec2 &p) { return ImLerp(c0, c1, ImSaturate((p.x - s0) / (s1 - s0))); });
            }

            const int cols = static_cast<int>(ImCeil(alp.GetWidth() / ce::checker)), rows = static_cast<int>(ImCeil(alp.GetHeight() / ce::checker));
            for (int y = 0; y < rows; ++y)
                for (int x = 0; x < cols; ++x)
                {
                    ImDrawFlags flags = ImDrawFlags_RoundCornersNone;
                    if (y == 0 && x == 0) flags |= ImDrawFlags_RoundCornersTopLeft;
                    if (y == 0 && x == cols - 1) flags |= ImDrawFlags_RoundCornersTopRight;
                    if (y == rows - 1 && x == 0) flags |= ImDrawFlags_RoundCornersBottomLeft;
                    if (y == rows - 1 && x == cols - 1) flags |= ImDrawFlags_RoundCornersBottomRight;
                    const ImVec2 a(alp.Min.x + x * ce::checker, alp.Min.y + y * ce::checker);
                    draw->AddRectFilled(a, ImMin(a + ImVec2(ce::checker, ce::checker), alp.Max), ImGui::GetColorU32(((x + y) & 1) ? ImVec4(0.55f, 0.55f, 0.55f, 1) : ImVec4(0.85f, 0.85f, 0.85f, 1)), flags ? r : 0.0f, flags);
                }
            const ImVec4 rgb(color[0], color[1], color[2], 1.0f);
            gradient_rect(draw, alp.Min, alp.Max, r, 0, [&](const ImVec2 &p) { return ImVec4(rgb.x, rgb.y, rgb.z, 1.0f - ImSaturate((p.y - alp.Min.y) / alp.GetHeight())); });

            const float cx = sv.Min.x + animate(storage, id + 24, s, ce::cursor_speed) * sv.GetWidth();
            const float cy = sv.Min.y + (1.0f - animate(storage, id + 25, v, ce::cursor_speed)) * sv.GetHeight();
            const float hx = hue.Min.x + animate(storage, id + 26, h, ce::cursor_speed) * hue.GetWidth();
            const float ay = alp.Min.y + (1.0f - animate(storage, id + 27, color[3], ce::cursor_speed)) * alp.GetHeight();

            const ImU32 white = ImGui::GetColorU32(ImVec4(1, 1, 1, 1));
            const ImU32 shadow = ImGui::GetColorU32(ImVec4(0, 0, 0, 0.45f));
            draw->PushClipRect(window->OuterRectClipped.Min, window->OuterRectClipped.Max, false);
            draw->AddCircleFilled(ImVec2(cx, cy), ce::cursor_radius, ImGui::GetColorU32(rgb), 20);
            draw->AddCircle(ImVec2(cx, cy), ce::cursor_radius, white, 20, 1.5f);

            const float ht = ImClamp(ay - ce::handle_height * 0.5f, alp.Min.y - 1.0f, alp.Max.y - ce::handle_height + 1.0f);
            const ImVec2 a0(alp.Min.x - ce::handle_overflow, ht), a1(alp.Max.x + ce::handle_overflow, ht + ce::handle_height);
            draw->AddRectFilled(a0 - ImVec2(1, 1), a1 + ImVec2(1, 1), shadow, 3.0f);
            draw->AddRectFilled(a0, a1, ImGui::GetColorU32(color::slider_thumb), 2.0f);

            const float hl = ImClamp(hx - ce::handle_height * 0.5f, hue.Min.x - 1.0f, hue.Max.x - ce::handle_height + 1.0f);
            const ImVec2 h0(hl, hue.Min.y - ce::handle_overflow), h1(hl + ce::handle_height, hue.Max.y + ce::handle_overflow);
            draw->AddRectFilled(h0 - ImVec2(1, 1), h1 + ImVec2(1, 1), shadow, 3.0f);
            draw->AddRectFilled(h0, h1, ImGui::GetColorU32(color::slider_thumb), 2.0f);
            draw->PopClipRect();

            ImGui::Dummy(ImVec2(0.0f, ce::bar_spacing - ImGui::GetStyle().ItemSpacing.y));
            const ImVec2 row = window->DC.CursorPos;
            const ImVec2 prev_max = row + ImVec2(ce::preview_height * 2.0f, ce::preview_height);
            draw->AddRectFilled(row, prev_max, ImGui::GetColorU32(ImVec4(color[0], color[1], color[2], color[3])), r);
            draw->AddRect(row, prev_max, ImGui::GetColorU32(color::dropdown_border), r);
            char hex[16];
            snprintf(hex, sizeof(hex), "#%02X%02X%02X", static_cast<int>(color[0] * 255.0f + 0.5f), static_cast<int>(color[1] * 255.0f + 0.5f), static_cast<int>(color[2] * 255.0f + 0.5f));
            ImFont *font = fonts::value ? fonts::value : ImGui::GetFont();
            const ImVec2 hex_size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, hex);
            const ImVec2 hex_pos(IM_TRUNC(prev_max.x + ce::bar_spacing), text::centered_y(font, row.y, ce::preview_height));
            const ImRect hex_rect(ImVec2(hex_pos.x, row.y), ImVec2(hex_pos.x + hex_size.x, row.y + ce::preview_height));
            const ImGuiID hex_id = ImGui::GetID("##hex");
            bool hex_hovered = false, hex_held = false;
            if (ImGui::ItemAdd(hex_rect, hex_id) && ImGui::ButtonBehavior(hex_rect, hex_id, &hex_hovered, &hex_held))
            {
                ImGui::SetClipboardText(hex);
                storage->SetFloat(id + 30, static_cast<float>(ImGui::GetTime()));
            }
            if (hex_hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            const float copied_at = storage->GetFloat(id + 30, -100.0f);
            const bool copied = ImGui::GetTime() - copied_at < ce::copied_duration;
            const float hex_hover = animate(storage, id + 31, hex_hovered || copied ? 1.0f : 0.0f, ce::animation_speed);
            draw->AddText(font, font->FontSize, hex_pos, ImGui::GetColorU32(ImLerp(ImGui::ColorConvertU32ToFloat4(color::slider_value), ImGui::ColorConvertU32ToFloat4(copied ? color::accent : color::text), hex_hover)), copied ? "copied" : hex);
            char pct[8];
            snprintf(pct, sizeof(pct), "%d%%", static_cast<int>(color[3] * 100.0f + 0.5f));
            const float pw = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, pct).x;
            draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(alp.Max.x - pw), text::centered_y(font, row.y, ce::preview_height)), ImGui::GetColorU32(color::slider_value), pct);
            ImGui::Dummy(ImVec2(alp.Max.x - pos.x, ce::preview_height));
            return changed;
        }
    }

    bool color_edit(const char *label, float color[4])
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        const ImGuiID id = window->GetID(label);
        const ImVec2 pos = window->DC.CursorPos;
        const float width = ImGui::GetContentRegionAvail().x;
        const ImRect bb(pos, pos + ImVec2(width, ce::height));
        const ImVec2 swatch_min(IM_TRUNC(bb.Max.x - ce::swatch_width), IM_TRUNC(pos.y + (ce::height - ce::swatch_height) * 0.5f));
        const ImRect swatch(swatch_min, swatch_min + ImVec2(ce::swatch_width, ce::swatch_height));

        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, id)) return false;

        bool hovered = false, held = false;
        const bool pressed = ImGui::ButtonBehavior(swatch, id, &hovered, &held);
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGuiStorage *storage = ImGui::GetStateStorage();
        bool open = storage->GetBool(id + 2, false);
        const bool opened = pressed && !open && variables::menu_open;
        if (pressed) open = !open;
        if (opened) variables::open_picker = id;
        if (!variables::menu_open || (open && variables::open_picker != id)) open = false;
        const float hover = animate(storage, id, hovered || open ? 1.0f : 0.0f, ce::animation_speed);
        const float shown = animate(storage, id + 1, open ? 1.0f : 0.0f, ce::animation_speed);

        ImDrawList *draw = window->DrawList;
        ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
        const char *end = ImGui::FindRenderedTextEnd(label);
        draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(pos.x), text::centered_y(font, pos.y, ce::height)), ImGui::GetColorU32(color::text), label, end);

        const ImVec4 fill(color[0], color[1], color[2], color[3]);
        const ImVec4 border = ImLerp(fill, ImVec4(1.0f, 1.0f, 1.0f, fill.w), ce::border_light + 0.25f * hover);
        draw->AddRectFilled(swatch.Min, swatch.Max, ImGui::GetColorU32(fill), ce::rounding);
        draw->AddRect(swatch.Min, swatch.Max, ImGui::GetColorU32(border), ce::rounding, 0, ce::border);

        bool changed = false;
        if (shown > 0.001f || open)
        {
            char name[64];
            ImFormatString(name, IM_ARRAYSIZE(name), "##color_picker_%08X", id);
            if (opened)
            {
                ImGui::SetNextWindowPos(ImVec2(swatch.Max.x, swatch.Max.y + ce::popup_spacing), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
                ImGui::SetNextWindowFocus();
            }
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * shown);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(ce::popup_padding, ce::popup_padding));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, ce::rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, ce::border);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, color::dropdown_background);
            ImGui::PushStyleColor(ImGuiCol_Border, color::dropdown_border);
            const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize | (open ? 0 : ImGuiWindowFlags_NoInputs);
            if (ImGui::Begin(name, nullptr, flags))
            {
                changed = picker(id, color);
                const bool inside = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
                if (open && !opened && !inside && !ImGui::IsMouseHoveringRect(swatch.Min, swatch.Max) && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))) open = false;
                if (open && variables::capturing_keybind == 0 && variables::escape_frame != ImGui::GetFrameCount() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                {
                    open = false;
                    variables::escape_frame = ImGui::GetFrameCount();
                }
            }
            ImGui::End();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(5);
        }
        storage->SetBool(id + 2, open);
        if (!open && variables::open_picker == id) variables::open_picker = 0;
        return changed;
    }
}
