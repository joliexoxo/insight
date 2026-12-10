#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/fonts.h"
#include "headers/widgets.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include <cctype>

namespace
{
    int capturing_frame = -1;

    bool is_bindable(ImGuiKey key)
    {
        if (key >= ImGuiKey_ReservedForModCtrl && key <= ImGuiKey_ReservedForModSuper) return false;
        if (key >= ImGuiKey_MouseWheelX && key <= ImGuiKey_MouseWheelY) return false;
        return key != ImGuiKey_Escape;
    }

    ImU32 mix(ImU32 a, ImU32 b, float t)
    {
        return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
    }

    ImGuiKey poll_key()
    {
        for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; ++key)
        {
            if (is_bindable(static_cast<ImGuiKey>(key)) && ImGui::IsKeyPressed(static_cast<ImGuiKey>(key), false)) return static_cast<ImGuiKey>(key);
        }
        return ImGuiKey_None;
    }

    void key_label(int key, char *buffer, size_t size)
    {
        if (key == ImGuiKey_None)
        {
            ImStrncpy(buffer, "NONE", size);
            return;
        }
        ImStrncpy(buffer, ImGui::GetKeyName(static_cast<ImGuiKey>(key)), size);
        for (char *c = buffer; *c; ++c) *c = static_cast<char>(toupper(static_cast<unsigned char>(*c)));
    }
}

namespace widgets
{
    bool keybind_button(const char *str_id, int *key)
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        using namespace element::keybind;
        ImGuiContext &g = *GImGui;
        const ImGuiID id = window->GetID(str_id);
        if (variables::capturing_keybind != 0 && (!variables::menu_open || ImGui::GetFrameCount() - capturing_frame > 1)) variables::capturing_keybind = 0;
        const float line_height = ImMax(height, window->DC.CurrLineSize.y);
        const ImVec2 pos(ImTrunc(window->DC.CursorPos.x), ImTrunc(window->DC.CursorPos.y + (line_height - height) * 0.5f));
        ImFont *font = fonts::keybind ? fonts::keybind : ImGui::GetFont();
        char label_text[32];
        if (variables::capturing_keybind == id) ImStrncpy(label_text, "...", sizeof(label_text));
        else key_label(*key, label_text, sizeof(label_text));
        const float target_w = ImMax(width, IM_TRUNC(font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, label_text).x + text_padding * 2.0f));
        ImGuiStorage *size_storage = ImGui::GetStateStorage();
        float cur_w = size_storage->GetFloat(id + 4, target_w);
        cur_w = ImLerp(cur_w, target_w, ImMin(1.0f, ImGui::GetIO().DeltaTime * animation_speed));
        if (ImFabs(cur_w - target_w) < 0.25f) cur_w = target_w;
        size_storage->SetFloat(id + 4, cur_w);
        const float box_w = IM_ROUND(cur_w);
        const ImRect bb(ImVec2(pos.x + width - box_w, pos.y), pos + ImVec2(width, height));

        ImGui::ItemSize(ImVec2(width, height));
        if (!ImGui::ItemAdd(bb, id)) return false;

        bool hovered, held;
        if (ImGui::ButtonBehavior(bb, id, &hovered, &held)) variables::capturing_keybind = id;
        if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        bool changed = false;
        const bool capturing = variables::capturing_keybind == id;
        if (capturing)
        {
            capturing_frame = ImGui::GetFrameCount();
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                variables::escape_frame = ImGui::GetFrameCount();
                changed = *key != ImGuiKey_None;
                *key = ImGuiKey_None;
                variables::capturing_keybind = 0;
            }
            else if (const ImGuiKey pressed = poll_key(); pressed != ImGuiKey_None && !ImGui::IsItemActivated())
            {
                changed = *key != pressed;
                *key = pressed;
                variables::capturing_keybind = 0;
            }
            if (changed) ImGui::MarkItemEdited(id);
        }

        const bool disabled = (g.CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
        ImGuiStorage *storage = ImGui::GetStateStorage();
        const float dt = ImGui::GetIO().DeltaTime;
        const float speed = ImMin(1.0f, dt * animation_speed);
        float hover = ImLerp(storage->GetFloat(id, 0.0f), hovered && !disabled ? 1.0f : 0.0f, speed);
        float capture = ImLerp(storage->GetFloat(id + 1, 0.0f), capturing ? 1.0f : 0.0f, speed);
        const bool was_capturing = storage->GetBool(id + 3, false);
        float reveal = storage->GetFloat(id + 2, 1.0f);
        if (capturing != was_capturing || changed) reveal = 0.0f;
        reveal = ImMin(1.0f, reveal + dt / reveal_duration);
        storage->SetFloat(id, hover);
        storage->SetFloat(id + 1, capture);
        storage->SetFloat(id + 2, reveal);
        storage->SetBool(id + 3, capturing);

        ImDrawList *draw = window->DrawList;
        draw->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(color::keybind_background), rounding);
        const float glow = ImMax(hover * 0.6f, capture);
        draw->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(mix(color::keybind_border, color::accent, glow)), rounding, 0, border);

        char text[32];
        if (capturing) ImStrncpy(text, "...", sizeof(text));
        else key_label(*key, text, sizeof(text));

        const float eased = reveal * reveal * (3.0f - 2.0f * reveal);
        float alpha = eased;
        if (capturing) alpha *= 0.55f + 0.45f * (0.5f + 0.5f * ImSin(static_cast<float>(ImGui::GetTime()) * 6.0f));
        ImU32 col = disabled ? color::text_disabled : mix(color::keybind_text, color::text, ImMax(hover * 0.5f, capture));
        ImVec4 cf = ImGui::ColorConvertU32ToFloat4(col);
        cf.w *= alpha;

        const ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
        const ImVec2 text_pos(ImTrunc(bb.Min.x + (bb.GetWidth() - text_size.x) * 0.5f), text::centered_y(font, bb.Min.y, height) + IM_ROUND((1.0f - eased) * 3.0f));
        const ImVec4 clip(bb.Min.x + border, bb.Min.y + border, bb.Max.x - border, bb.Max.y - border);
        draw->AddText(font, font_size, text_pos, ImGui::GetColorU32(cf), text, nullptr, 0.0f, &clip);
        return changed;
    }

    bool keybind(const char *label, int *key)
    {
        ImGui::PushID(label);
        const float right = ImGui::GetContentRegionMax().x;
        const bool disabled = (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, disabled ? color::text_disabled : color::text);
        ImGui::TextUnformatted(label, ImGui::FindRenderedTextEnd(label));
        ImGui::PopStyleColor();
        ImGui::SameLine(right - element::keybind::width);
        const bool changed = keybind_button("##key", key);
        ImGui::PopID();
        return changed;
    }
}
