#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "headers/fonts.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"

namespace widgets
{
    namespace
    {
        void draw_title(const char *label)
        {
            ImGuiWindow *window = ImGui::GetCurrentWindow();
            namespace ch = element::child;
            ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
            const ImVec2 pos = window->DC.CursorPos;
            const float width = ImGui::GetContentRegionAvail().x;
            ImDrawList *draw = window->DrawList;
            const char *end = ImGui::FindRenderedTextEnd(label);
            const ImVec2 size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, label, end);
            draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(pos.x), text::centered_y(font, pos.y, ch::title_height)), ImGui::GetColorU32(color::text), label, end);

            const float line_x = IM_TRUNC(pos.x + size.x + ch::title_spacing);
            const float line_y = IM_TRUNC(pos.y + (ch::title_height - ch::divider) * 0.5f);
            if (line_x < pos.x + width) draw->AddRectFilled(ImVec2(line_x, line_y), ImVec2(pos.x + width, line_y + ch::divider), ImGui::GetColorU32(color::child_divider));
            ImGui::Dummy(ImVec2(width, ch::title_height));
        }
    }

    void child_columns(const std::vector<std::function<void()>> &columns)
    {
        if (columns.empty() || ImGui::GetCurrentWindow()->SkipItems) return;
        namespace ch = element::child;
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        const float usable = avail.x - (ch::page_padding_right - element::page::padding);
        const int count = static_cast<int>(columns.size());
        const float width = IM_TRUNC((usable - ch::column_spacing * (count - 1)) / count);

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ch::column_spacing, 0.0f));
        for (int i = 0; i < count; ++i)
        {
            if (i > 0) ImGui::SameLine();
            ImGui::PushID(i);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::BeginChild("##column", ImVec2(width, avail.y), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);
            ImGui::PopStyleVar();
            if (columns[i]) columns[i]();
            ImGui::EndChild();
            ImGui::PopID();
        }
        ImGui::PopStyleVar();
    }

    void spacing(float top, float bottom, const std::function<void()> &content)
    {
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + top);
        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0f));
        if (content) content();
        ImGui::PopStyleVar();
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0.0f, bottom - ImGui::GetStyle().ItemSpacing.y > 0.0f ? bottom - ImGui::GetStyle().ItemSpacing.y : 0.0f));
    }

    void child_stack(const std::vector<child_t> &children)
    {
        if (children.empty() || ImGui::GetCurrentWindow()->SkipItems) return;
        namespace ch = element::child;
        const float width = ImGui::GetContentRegionAvail().x;

        for (size_t i = 0; i < children.size(); ++i)
        {
            const child_t &child = children[i];
            if (i > 0) ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ch::stack_spacing);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(element::child::item_spacing_x, child.spacing));
            ImGui::BeginChild(child.id, ImVec2(width, 0.0f), ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);
            if (child.title) draw_title(child.title);
            if (child.draw) child.draw();
            ImGui::EndChild();
            ImGui::PopStyleVar(2);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);
        }
    }
}
