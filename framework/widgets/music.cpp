#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/fonts.h"
#include "headers/widgets.h"
#include "helpers/overlay/drag.h"
#include "helpers/texture/cover.h"
#include "helpers/texture/tab_icons.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include "spotify/spotify.h"
#include <memory>
#include <string>
#include <vector>

namespace widgets
{
    namespace
    {
        namespace mu = element::music;

        std::unique_ptr<spotify::c_watcher> watcher;

        ImU32 fade(ImU32 col, float alpha)
        {
            ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
            c.w *= alpha;
            return ImGui::ColorConvertFloat4ToU32(c);
        }

        bool control(ImDrawList *draw, const ImVec2 &min, float shown, tab_icons::icon_t icon, int slot)
        {
            const ImVec2 max = min + ImVec2(mu::control_size, mu::control_size);
            const bool hovered = shown > 0.99f && !ImGui::GetIO().WantCaptureMouse && ImGui::IsMouseHoveringRect(min - ImVec2(3, 3), max + ImVec2(3, 3), false);
            ImGuiStorage *storage = ImGui::GetStateStorage();
            const ImGuiID key = ImHashStr("##music_control") + slot;
            float hover = storage->GetFloat(key, 0.0f);
            hover = ImLerp(hover, hovered ? 1.0f : 0.0f, ImMin(1.0f, ImGui::GetIO().DeltaTime * mu::animation_speed * 1.5f));
            storage->SetFloat(key, hover);
            const ImU32 col = fade(ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(color::music_control), ImGui::ColorConvertU32ToFloat4(color::accent), hover)), shown);
            draw->AddImage(tab_icons::texture(icon), min, max, ImVec2(0, 0), ImVec2(1, 1), col);
            if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            return hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
        }

        float wave_noise(int i, float t)
        {
            const float a = ImSin(t * (2.1f + (i % 5) * 0.37f) + i * 1.7f);
            const float b = ImSin(t * (3.3f + (i % 7) * 0.29f) + i * 0.9f);
            return 0.5f + 0.25f * a + 0.25f * b;
        }

        void marquee(ImDrawList *draw, ImFont *font, const std::string &text, float x, float y, float width, ImU32 col, float elapsed)
        {
            const float text_width = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text.c_str()).x;
            if (text_width <= width)
            {
                draw->AddText(font, font->FontSize, ImVec2(x, y), col, text.c_str());
                return;
            }

            const float loop = text_width + mu::marquee_gap;
            const float cycle = mu::marquee_pause + loop / mu::marquee_speed;
            const float t = ImFmod(ImMax(elapsed, 0.0f), cycle);
            const float offset = t < mu::marquee_pause ? 0.0f : (t - mu::marquee_pause) * mu::marquee_speed;

            const int start = draw->VtxBuffer.Size;
            draw->AddText(font, font->FontSize, ImVec2(IM_ROUND(x - offset), y), col, text.c_str());
            draw->AddText(font, font->FontSize, ImVec2(IM_ROUND(x - offset + loop), y), col, text.c_str());

            const float left = ImSaturate(offset / mu::marquee_fade);
            for (int i = start; i < draw->VtxBuffer.Size; ++i)
            {
                ImDrawVert &vtx = draw->VtxBuffer[i];
                const float fade_left = ImLerp(1.0f, ImSaturate((vtx.pos.x - x) / mu::marquee_fade), left);
                const float fade_right = ImSaturate((x + width - vtx.pos.x) / mu::marquee_fade);
                const ImU32 a = static_cast<ImU32>(((vtx.col >> IM_COL32_A_SHIFT) & 0xFF) * fade_left * fade_right + 0.5f);
                vtx.col = (vtx.col & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
            }
        }

        void spectrum_bar(ImDrawList *draw, const ImVec2 &min, const ImVec2 &max, float shown)
        {
            const float height = max.y - min.y;
            for (int i = 0; i < 3; ++i)
            {
                const float y0 = min.y + height * color::spectrum_positions[i], y1 = min.y + height * color::spectrum_positions[i + 1];
                const ImU32 c0 = fade(color::spectrum_stops[i], shown), c1 = fade(color::spectrum_stops[i + 1], shown);
                draw->AddRectFilledMultiColor(ImVec2(min.x, y0), ImVec2(max.x, y1), c0, c0, c1, c1);
            }
        }
    }

    void music(bool enabled)
    {
        if (!watcher && enabled)
        {
            watcher = std::make_unique<spotify::c_watcher>();
            watcher->start();
        }
        const spotify::track_t track = watcher ? watcher->snapshot() : spotify::track_t{};
        const bool available = enabled && track.valid;

        const float dt = ImGui::GetIO().DeltaTime;
        const float time = static_cast<float>(ImGui::GetTime());
        static float shown = 0.0f, reveal = 0.0f;
        shown = ImLerp(shown, enabled ? 1.0f : 0.0f, ImMin(1.0f, dt * mu::animation_speed));
        reveal = ImClamp(reveal + (available ? dt : -dt) / mu::reveal_duration, 0.0f, 1.0f);
        if (shown < 0.01f)
        {
            if (!enabled) music_release();
            return;
        }

        const auto ease = [](float t) { return t * t * (3.0f - 2.0f * t); };

        static std::string shown_key, shown_title, shown_artist;
        static std::vector<std::uint8_t> shown_cover;
        static float swap = 1.0f;
        const std::string key = track.title + '\n' + track.artist;
        if (available)
        {
            if (shown_key.empty())
            {
                shown_key = key;
                shown_title = track.title;
                shown_artist = track.artist.empty() ? track.album : track.artist;
            }
            else if (key != shown_key && swap >= 1.0f)
                swap = 0.0f;
        }
        const float previous_swap = swap;
        swap = ImMin(1.0f, swap + dt / mu::swap_duration);
        if (available && previous_swap < 0.5f && swap >= 0.5f)
        {
            shown_key = key;
            shown_title = track.title;
            shown_artist = track.artist.empty() ? track.album : track.artist;
            shown_cover.clear();
        }
        if (available && key == shown_key && swap >= 0.5f && track.thumbnail.size() != shown_cover.size()) shown_cover = track.thumbnail;
        const bool exiting = swap < 0.5f;
        const float swap_t = ease(exiting ? swap * 2.0f : (swap - 0.5f) * 2.0f);
        const float swap_alpha = exiting ? 1.0f - swap_t : swap_t;
        const float swap_offset = exiting ? -mu::swap_distance * swap_t : mu::swap_distance * (1.0f - swap_t);

        const float revealed = ease(reveal);
        const float phase = ImFmod(time, mu::pulse_duration) / mu::pulse_duration;
        const float pulse = phase < 0.5f ? 1.0f - ease(phase * 2.0f) * 0.5f : 0.5f + ease((phase - 0.5f) * 2.0f) * 0.5f;
        const float skeleton = shown * (1.0f - revealed) * pulse;
        const float content = shown * revealed;
        const float text_alpha = content * swap_alpha;
        const ImU32 bone = color::music_skeleton;

        ImDrawList *draw = ImGui::GetForegroundDrawList();
        const ImGuiViewport *viewport = ImGui::GetMainViewport();
        const ImVec2 base = overlay::place(ImHashStr("##music"), &variables::music_x, &variables::music_y, ImVec2(mu::width, mu::height), ImVec2(mu::margin, viewport->Size.y - mu::margin - mu::height), shown > 0.99f, ImVec2(mu::width - mu::padding_x - mu::controls_hit, mu::padding_top - 3.0f), ImVec2(mu::width, mu::padding_top + mu::title_height + 3.0f));
        const ImVec2 min = ImTrunc(base + ImVec2(0.0f, mu::slide * (1.0f - shown)));
        const ImVec2 max = min + ImVec2(mu::width, mu::height);

        static std::string marquee_title;
        static double marquee_start = 0.0;
        if (marquee_title != shown_title)
        {
            marquee_title = shown_title;
            marquee_start = ImGui::GetTime();
        }
        const float marquee_time = static_cast<float>(ImGui::GetTime() - marquee_start);

        shadow(draw, min, max, mu::rounding, mu::shadow_offset, mu::shadow_blur, mu::shadow_alpha * shown);
        draw->AddRectFilled(min, max, fade(color::music_background, shown), mu::rounding);

        const ImVec2 art = min + ImVec2(mu::padding_x, mu::padding_top);
        const ImVec2 art_max = art + ImVec2(mu::artwork_width, mu::artwork_height);
        draw->AddRectFilled(art, art_max, fade(bone, skeleton), mu::artwork_rounding);
        draw->AddRectFilled(art, art_max, fade(color::music_spectrum, content), mu::artwork_rounding);
        static std::size_t cover_size = 0;
        static ImTextureID texture = nullptr;
        if (shown_cover.size() != cover_size)
        {
            cover_size = shown_cover.size();
            texture = shown_cover.empty() ? nullptr : cover::update(shown_cover);
        }
        if (texture && text_alpha > 0.001f) draw->AddImageRounded(texture, art, art_max, ImVec2(0, 0), ImVec2(1, 1), fade(IM_COL32_WHITE, text_alpha), mu::artwork_rounding);
        draw->AddRect(art, art_max, fade(color::accent, content), mu::artwork_rounding, 0, mu::artwork_border);

        const ImVec2 details(art.x + mu::artwork_width + mu::artwork_spacing, art.y);
        const float details_width = max.x - mu::padding_x - details.x;
        const float controls_width = mu::control_size * 3.0f + mu::control_spacing * 2.0f;
        const float title_width = details_width - controls_width - mu::title_spacing;
        ImFont *title = fonts::title ? fonts::title : ImGui::GetFont();
        const float title_mid = details.y + mu::title_height * 0.5f;
        draw->AddRectFilled(ImVec2(details.x, title_mid - 2.0f), ImVec2(details.x + title_width * 0.68f, title_mid + 2.0f), fade(bone, skeleton), 2.0f);
        draw->PushClipRect(ImVec2(details.x, details.y - 2.0f), ImVec2(details.x + title_width, details.y + mu::title_height + 2.0f), true);
        marquee(draw, title, shown_title, details.x, text::centered_y(title, details.y, mu::title_height) + IM_ROUND(swap_offset), title_width, fade(color::music_title, text_alpha), marquee_time);
        draw->PopClipRect();

        float cx = details.x + details_width - controls_width;
        const float cy = IM_ROUND(title_mid - mu::control_size * 0.5f);
        if (control(draw, ImVec2(cx, cy), content, tab_icons::icon_t::skip_back, 0) && watcher) watcher->previous();
        cx += mu::control_size + mu::control_spacing;
        if (control(draw, ImVec2(cx, cy), content, track.playing ? tab_icons::icon_t::pause : tab_icons::icon_t::play, 1) && watcher) watcher->toggle();
        cx += mu::control_size + mu::control_spacing;
        if (control(draw, ImVec2(cx, cy), content, tab_icons::icon_t::skip_forward, 2) && watcher) watcher->next();

        const ImVec2 song(details.x, details.y + mu::title_height + mu::details_spacing);
        const float song_mid = song.y + mu::song_height * 0.5f;
        draw->AddImage(tab_icons::texture(tab_icons::icon_t::spotify), song, song + ImVec2(mu::logo_size, mu::logo_size), ImVec2(0, 0), ImVec2(1, 1), fade(IM_COL32_WHITE, shown));
        const float text_x = song.x + mu::logo_size + mu::logo_spacing;
        const float text_width = details.x + details_width - text_x;
        draw->AddRectFilled(ImVec2(text_x, song_mid - 2.0f), ImVec2(text_x + text_width * 0.46f, song_mid + 2.0f), fade(bone, skeleton), 2.0f);
        ImFont *font = fonts::value ? fonts::value : ImGui::GetFont();
        draw->PushClipRect(ImVec2(text_x, song.y - 2.0f), ImVec2(text_x + text_width, song.y + mu::song_height + 2.0f), true);
        marquee(draw, font, shown_artist, text_x, text::centered_y(font, song.y, mu::song_height) + IM_ROUND(swap_offset), text_width, fade(color::text, text_alpha), marquee_time);
        draw->PopClipRect();

        const ImVec2 sp_min(min.x + mu::padding_x, art_max.y + mu::spacing);
        const ImVec2 sp_max(max.x - mu::padding_x, sp_min.y + mu::spectrum_height);
        draw->AddRectFilled(sp_min, sp_max, fade(color::music_spectrum, shown), mu::spectrum_rounding);
        draw->AddRect(sp_min, sp_max, fade(color::music_spectrum_border, shown), mu::spectrum_rounding);

        static float bars[spotify::level_count] = {};
        static float envelope = 0.0f;
        const bool live = watcher && watcher->spectrum_live();
        const auto spectrum = live ? watcher->spectrum() : std::array<float, spotify::level_count>{};
        const auto levels = watcher ? watcher->audio_levels() : std::array<float, spotify::level_count>{};
        const bool playing = available && track.playing;
        const float level = playing ? ImMax(levels[spotify::level_count - 1], levels[spotify::level_count - 2]) : 0.0f;
        envelope = ImLerp(envelope, level, ImMin(1.0f, dt * (level > envelope ? mu::wave_attack : mu::wave_release)));

        const float bars_width = spotify::level_count * mu::bar_width + (spotify::level_count - 1) * mu::bar_spacing;
        const float bars_x = IM_TRUNC(sp_min.x + (sp_max.x - sp_min.x - bars_width) * 0.5f);
        const float bottom = sp_max.y - mu::spectrum_padding_bottom - 1.0f;
        const float tallest = bottom - (sp_min.y + mu::spectrum_top);
        draw->PushClipRect(sp_min, sp_max, true);
        for (int i = 0; i < spotify::level_count; ++i)
        {
            const float x = bars_x + i * (mu::bar_width + mu::bar_spacing);
            const float idle_at = static_cast<float>(i) * (IM_ARRAYSIZE(mu::idle_levels) - 1) / (spotify::level_count - 1);
            const int idle_index = static_cast<int>(idle_at);
            const float idle = ImLerp(mu::idle_levels[idle_index], mu::idle_levels[ImMin(idle_index + 1, IM_ARRAYSIZE(mu::idle_levels) - 1)], idle_at - idle_index);
            draw->AddRectFilled(ImVec2(x, bottom - idle), ImVec2(x + mu::bar_width, bottom), fade(bone, skeleton), mu::bar_rounding);

            float target = 0.0f;
            if (playing) target = live ? spectrum[i] : envelope * ImClamp(idle / 23.0f * 0.6f + wave_noise(i, time) * 0.6f, 0.08f, 1.0f);
            bars[i] = ImLerp(bars[i], target, ImMin(1.0f, dt * (target > bars[i] ? mu::wave_attack : mu::wave_release)));
            const float h = tallest * bars[i];
            if (content > 0.001f && h >= mu::bar_min) spectrum_bar(draw, ImVec2(x, bottom - h), ImVec2(x + mu::bar_width, bottom), content);
        }
        draw->PopClipRect();
    }

    void music_release()
    {
        if (watcher) watcher->stop();
        watcher.reset();
    }
}
