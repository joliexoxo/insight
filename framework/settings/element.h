#pragma once

namespace element
{
    namespace menu_transition
    {
        inline constexpr float open_duration = 0.28f;
        inline constexpr float close_duration = 0.22f;
        inline constexpr float hidden_scale = 0.94f;
    }

    namespace window
    {
        inline constexpr float width = 460.0f;
        inline constexpr float height = 401.0f;
        inline constexpr float rounding = 9.0f;
        inline constexpr float shadow_offset = 16.0f;
        inline constexpr float shadow_blur = 40.0f;
        inline constexpr float shadow_alpha = 0.45f;
        inline constexpr float shadow_near_offset = 2.0f;
        inline constexpr float shadow_near_blur = 8.0f;
        inline constexpr float shadow_near_alpha = 0.22f;
    }

    namespace font
    {
        inline constexpr float label_size = 12.0f;
    }

    namespace icon
    {
        inline constexpr float size = 24.0f;
        inline constexpr float raster_scale = 2.0f;
    }

    namespace page
    {
        inline constexpr float padding = 16.0f;
        inline constexpr float fade_speed = 18.0f;
    }

    namespace header
    {
        inline constexpr float height = 45.0f;
        inline constexpr float separator = 1.0f;
        inline constexpr float padding_left = 16.0f;
        inline constexpr float padding_right = 23.0f;
        inline constexpr float logo_height = 26.0f;
        inline constexpr float logo_y = 9.0f;
        inline constexpr float actions_y = 15.0f;
        inline constexpr float actions_spacing = 16.0f;
        inline constexpr float search_size = 14.0f;
        inline constexpr float close_size = 13.0f;
        inline constexpr float animation_speed = 12.0f;
        inline constexpr float subtab_top = 1.0f;
        inline constexpr float subtab_spacing = 17.0f;
        inline constexpr float subtab_height = 13.0f;
        inline constexpr float subtab_gap = 21.0f;
        inline constexpr float breadcrumb_width = 71.0f;
        inline constexpr float breadcrumb_icon = 12.0f;
        inline constexpr float subtab_y = 17.0f;
        inline constexpr float breadcrumb_label_x = 19.5f;
        inline constexpr float breadcrumb_chevron_stroke = 0.875f;
    }

    namespace sidebar
    {
        inline constexpr float width = 76.0f;
        inline constexpr float separator = 1.0f;
        inline constexpr float padding_top = 25.0f;
        inline constexpr float padding_bottom = 20.0f;
        inline constexpr float primary_spacing = 26.0f;
        inline constexpr float footer_spacing = 17.0f;
        inline constexpr float avatar_size = 32.0f;
        inline constexpr float hit_padding = 8.0f;
        inline constexpr float animation_speed = 10.0f;
        inline constexpr float gradient_speed = 0.6f;
        inline constexpr float gradient_middle = 0.48f;
    }

    namespace checkbox
    {
        inline constexpr float size = 14.0f;
        inline constexpr float rounding = 4.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float label_spacing = 8.0f;
        inline constexpr float check_thickness = 1.5f;
        inline constexpr float animation_speed = 12.0f;
    }

    namespace keybind
    {
        inline constexpr float width = 40.0f;
        inline constexpr float height = 15.0f;
        inline constexpr float rounding = 3.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float font_size = 9.0f;
        inline constexpr float animation_speed = 14.0f;
        inline constexpr float reveal_duration = 0.18f;
        inline constexpr float text_padding = 7.0f;
    }

    namespace dropdown
    {
        inline constexpr float top_padding = 5.0f;
        inline constexpr float label_height = 15.0f;
        inline constexpr float label_spacing = 2.0f;
        inline constexpr float height = 24.0f;
        inline constexpr float rounding = 3.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float padding_x = 8.0f;
        inline constexpr float arrow_size = 10.0f;
        inline constexpr float arrow_stroke = 1.167f;
        inline constexpr float item_height = 20.0f;
        inline constexpr float list_padding = 3.0f;
        inline constexpr float row_rounding = 2.0f;
        inline constexpr float popup_spacing = 3.0f;
        inline constexpr float animation_speed = 14.0f;
        inline constexpr float open_duration = 0.16f;
    }

    namespace child
    {
        inline constexpr float item_spacing_x = 8.0f;
        inline constexpr float content_spacing = 10.0f;
        inline constexpr float title_height = 15.0f;
        inline constexpr float title_spacing = 8.0f;
        inline constexpr float divider = 1.0f;
        inline constexpr float stack_spacing = 20.0f;
        inline constexpr float column_spacing = 24.0f;
        inline constexpr float page_padding_right = 20.0f;
        inline constexpr float content_spacing_tight = 9.0f;
        inline constexpr float fov_radius_top = 3.0f;
        inline constexpr float fov_radius_bottom = 9.0f;
    }

    namespace watermark
    {
        inline constexpr float margin = 10.0f;
        inline constexpr float height = 28.0f;
        inline constexpr float padding_x = 10.0f;
        inline constexpr float rounding = 6.0f;
        inline constexpr float accent = 2.0f;
        inline constexpr float brand_spacing = 4.0f;
        inline constexpr float spacing = 8.0f;
        inline constexpr float separator = 1.0f;
        inline constexpr float separator_height = 14.0f;
        inline constexpr float font_size = 11.0f;
        inline constexpr float shadow_offset = 2.0f;
        inline constexpr float shadow_size = 9.0f;
        inline constexpr float shadow_alpha = 0.14f;
        inline constexpr float slide = 6.0f;
        inline constexpr float animation_speed = 10.0f;
    }

    namespace music
    {
        inline constexpr float margin = 10.0f;
        inline constexpr float width = 215.0f;
        inline constexpr float height = 106.0f;
        inline constexpr float rounding = 8.0f;
        inline constexpr float padding_x = 12.0f;
        inline constexpr float padding_top = 10.0f;
        inline constexpr float spacing = 7.0f;
        inline constexpr float shadow_offset = 12.0f;
        inline constexpr float shadow_blur = 24.0f;
        inline constexpr float shadow_alpha = 0.26f;
        inline constexpr float artwork_width = 41.0f;
        inline constexpr float artwork_height = 42.0f;
        inline constexpr float artwork_rounding = 2.0f;
        inline constexpr float artwork_border = 1.0f;
        inline constexpr float artwork_spacing = 9.0f;
        inline constexpr float title_size = 16.0f;
        inline constexpr float title_height = 19.0f;
        inline constexpr float title_spacing = 10.0f;
        inline constexpr float details_spacing = 4.0f;
        inline constexpr float control_size = 10.0f;
        inline constexpr float control_spacing = 6.0f;
        inline constexpr float song_height = 13.0f;
        inline constexpr float logo_size = 13.0f;
        inline constexpr float logo_spacing = 3.0f;
        inline constexpr float spectrum_height = 35.0f;
        inline constexpr float spectrum_rounding = 4.0f;
        inline constexpr float spectrum_padding_bottom = 4.0f;
        inline constexpr float spectrum_top = 5.0f;
        inline constexpr float bar_width = 3.0f;
        inline constexpr float bar_spacing = 2.0f;
        inline constexpr float marquee_speed = 22.0f;
        inline constexpr float marquee_pause = 1.6f;
        inline constexpr float marquee_gap = 28.0f;
        inline constexpr float marquee_fade = 10.0f;
        inline constexpr float controls_hit = 48.0f;
        inline constexpr float bar_min = 2.0f;
        inline constexpr float animation_speed = 10.0f;
        inline constexpr float slide = 6.0f;
        inline constexpr float reveal_duration = 0.4f;
        inline constexpr float pulse_duration = 1.0f;
        inline constexpr float bar_rounding = 0.4f;
        inline constexpr float idle_levels[26] = {11, 11, 6, 4, 4, 16, 23, 18, 9, 7, 12, 14, 12, 10, 13, 12, 6, 4, 4, 9, 11, 9, 10, 13, 11, 5};
        inline constexpr float swap_duration = 0.5f;
        inline constexpr float swap_distance = 5.0f;
        inline constexpr float wave_attack = 28.0f;
        inline constexpr float wave_release = 7.0f;
    }

    namespace profile
    {
        inline constexpr float width = 200.0f;
        inline constexpr float spacing = 10.0f;
        inline constexpr float padding = 14.0f;
        inline constexpr float rounding = 6.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float avatar_size = 36.0f;
        inline constexpr float avatar_spacing = 11.0f;
        inline constexpr float ring = 1.0f;
        inline constexpr float status_size = 8.0f;
        inline constexpr float name_spacing = 4.0f;
        inline constexpr float role_height = 15.0f;
        inline constexpr float badge_padding = 6.0f;
        inline constexpr float badge_rounding = 3.0f;
        inline constexpr float section_spacing = 12.0f;
        inline constexpr float row_spacing = 8.0f;
        inline constexpr float heading_size = 13.0f;
        inline constexpr float open_duration = 0.18f;
        inline constexpr float close_duration = 0.1f;
        inline constexpr float slide = 6.0f;
        inline constexpr float avatar_hover_ring = 1.5f;
        inline constexpr float shadow_offset = 6.0f;
        inline constexpr float shadow_blur = 18.0f;
        inline constexpr float shadow_alpha = 0.4f;
    }

    namespace search
    {
        inline constexpr float width = 160.0f;
        inline constexpr float height = 22.0f;
        inline constexpr float icon_spacing = 10.0f;
        inline constexpr float padding_x = 8.0f;
        inline constexpr float text_offset = 1.0f;
        inline constexpr float caret_width = 1.0f;
        inline constexpr float caret_speed = 28.0f;
        inline constexpr float caret_hold = 0.5f;
        inline constexpr float caret_blink = 6.0f;
        inline constexpr float rounding = 3.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float item_height = 20.0f;
        inline constexpr float list_padding = 3.0f;
        inline constexpr float row_rounding = 2.0f;
        inline constexpr float results_spacing = 4.0f;
        inline constexpr int max_results = 6;
        inline constexpr float animation_speed = 16.0f;
    }

    namespace color_edit
    {
        inline constexpr float height = 15.0f;
        inline constexpr float swatch_width = 24.0f;
        inline constexpr float swatch_height = 14.0f;
        inline constexpr float rounding = 4.0f;
        inline constexpr float border = 1.0f;
        inline constexpr float border_light = 0.35f;
        inline constexpr float popup_spacing = 6.0f;
        inline constexpr float popup_padding = 8.0f;
        inline constexpr float picker_size = 130.0f;
        inline constexpr float bar_width = 10.0f;
        inline constexpr float bar_spacing = 8.0f;
        inline constexpr float picker_rounding = 3.0f;
        inline constexpr float cursor_radius = 5.0f;
        inline constexpr float handle_height = 4.0f;
        inline constexpr float handle_overflow = 2.0f;
        inline constexpr float checker = 5.0f;
        inline constexpr float preview_height = 16.0f;
        inline constexpr float copied_duration = 1.2f;
        inline constexpr float cursor_speed = 22.0f;
        inline constexpr float animation_speed = 14.0f;
    }

    namespace slider
    {
        inline constexpr float label_height = 15.0f;
        inline constexpr float track_height = 6.0f;
        inline constexpr float line = 2.0f;
        inline constexpr float thumb_radius = 3.0f;
        inline constexpr float thumb_radius_active = 4.0f;
        inline constexpr float value_size = 11.0f;
        inline constexpr float animation_speed = 16.0f;
    }
}
