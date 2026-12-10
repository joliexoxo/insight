#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/gui.h"
#include "imgui/imgui.h"
#include "headers/widgets.h"
#include "helpers/pages/pages.h"
#include "imgui/imgui_internal.h"
#include "helpers/texture/tab_icons.h"
#include "helpers/animation/menu_transition.h"
#include "helpers/theme/accent.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include "helpers/render/menu_composite.h"

namespace
{
    bool accent_dirty = false;

    void register_pages()
    {
        pages::set_subtabs(variables::tab_aim, {"general", "accuracy", "triggerbot"});
        pages::set_subtabs(variables::tab_visuals, {"players", "world", "local"});
        pages::set_subtabs(variables::tab_misc, {"movement", "other"});
        pages::set_subtabs(variables::tab_players, {"list"});
        pages::set_subtabs(variables::tab_settings, {"menu", "configs"});

        pages::add(variables::tab_settings, 0, []() {
            widgets::child_columns({
                []() {
                    widgets::child_stack({
                        {"menu", "menu", []() {
                             widgets::checkbox("watermark", &variables::watermark);
                             widgets::checkbox("music", &variables::music);
                             if (widgets::color_edit("accent", variables::accent)) accent_dirty = true;
                         }},
                    });
                },
                []() {},
            });
        });

        pages::add(variables::tab_aim, 0, []() {
            widgets::child_columns({
                []() {
                    widgets::child_stack({
                        {"aimbot", "aimbot", []() {
                             static bool aimbot = true, silent = false;
                             static int aimbot_key = ImGuiKey_MouseX1, silent_key = 0, target = 0;
                             widgets::checkbox("aimbot", &aimbot, &aimbot_key);
                             widgets::checkbox("silent aim", &silent, &silent_key);
                             widgets::dropdown("target", &target, {"Head", "Neck", "Chest", "Stomach", "Closest"});
                         }},
                        {"smoothing", "aim lock & smoothing", []() {
                             static bool smoothing = true;
                             static int smoothing_key = 0;
                             static float smoothness = 5.0f;
                             widgets::checkbox("smoothing", &smoothing, &smoothing_key);
                             widgets::slider_float("smoothness", &smoothness, 0.0f, 20.0f);
                         }},
                    });
                },
                []() {
                    widgets::child_stack({
                        {"fov", "fov settings", []() {
                             static bool draw_fov = true;
                             static int fov_radius = 120;
                             widgets::checkbox("draw fov", &draw_fov);
                             widgets::spacing(element::child::fov_radius_top, element::child::fov_radius_bottom, []() {
                                 widgets::slider_int("fov radius", &fov_radius, 0, 500, "%d px");
                             });
                             static float fov_color[4] = {1.0f, 48.0f / 255.0f, 73.0f / 255.0f, 1.0f};
                             widgets::color_edit("fov color", fov_color);
                         }, element::child::content_spacing_tight},
                        {"checks", "target checks", []() {
                             static bool visible = true, team = false, alive = true;
                             widgets::checkbox("visible check", &visible);
                             widgets::checkbox("team check", &team);
                             widgets::checkbox("alive check", &alive);
                         }},
                    });
                },
            });
        });
    }
}

void c_gui::pages(bool interactive)
{
    static bool registered = false;
    if (!registered)
    {
        register_pages();
        registered = true;
    }

    ImGui::SetNextWindowSize(ImVec2(element::window::width, element::window::height), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, element::window::rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, color::window_background);
    ImGui::Begin("insight", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | (interactive ? 0 : ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMove));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    {
        ImGuiWindow *menu = ImGui::GetCurrentWindow();
        ImDrawList *bg = ImGui::GetBackgroundDrawList();
        namespace wd = element::window;
        const ImVec2 center = menu->Pos + menu->Size * 0.5f;
        const ImVec2 min = center - menu->Size * 0.5f * menu_scale, max = center + menu->Size * 0.5f * menu_scale;
        widgets::shadow(bg, min, max, wd::rounding * menu_scale, wd::shadow_offset, wd::shadow_blur, wd::shadow_alpha * menu_progress);
        widgets::shadow(bg, min, max, wd::rounding * menu_scale, wd::shadow_near_offset, wd::shadow_near_blur, wd::shadow_near_alpha * menu_progress);
    }

    widgets::sidebar(&variables::tab);
    widgets::profile(&variables::profile_open);
    pages::update(variables::tab);

    ImGui::SetCursorPos(ImVec2(element::sidebar::width, 0.0f));
    ImGui::BeginChild("content", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);
    {
        const widgets::header_action_t action = widgets::header();
        if (action == widgets::header_action_t::close) variables::menu_open = false;
        if (action == widgets::header_action_t::search) variables::search_open = !variables::search_open;

        static const char *tab_title[variables::tab_count] = {"aimbot", "visuals", "misc", "players", "settings"};
        widgets::search(&variables::search_open, &variables::tab, tab_title, variables::tab_count);
        const ImVec2 content_pos = ImGui::GetCurrentWindow()->Pos;
        ImGui::SetCursorScreenPos(content_pos + ImVec2(element::page::padding, element::header::height + element::header::subtab_y - element::header::subtab_top));
        widgets::subtabs(variables::tab, tab_title[variables::tab], pages::subtabs(variables::tab), pages::subtab(variables::tab));
        ImGui::SetCursorScreenPos(ImVec2(content_pos.x, ImGui::GetCursorScreenPos().y));

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(element::page::padding, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, pages::alpha());
        ImGui::BeginChild("page", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysUseWindowPadding);
        pages::render();
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
    }
    ImGui::EndChild();
    ImGui::End();
}

void c_gui::draw()
{
    if (accent_dirty)
    {
        accent::apply(variables::accent);
        accent_dirty = false;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Insert, false))
    {
        variables::menu_open = !variables::menu_open;
    }

    widgets::watermark(variables::watermark);
    widgets::music(variables::music);

    static animation::menu_transition menu;
    menu.update(variables::menu_open);
    menu_progress = menu.progress;
    menu_scale = menu.scale();
    if (menu.visible())
    {
        pages(menu.interactive());
        menu.apply(ImGui::FindWindowByName("insight"));
    }
}

void c_gui::render(ImDrawData *data)
{
    menu_composite::render(data);
}
