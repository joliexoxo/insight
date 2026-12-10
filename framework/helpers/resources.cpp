#include "headers/fonts.h"
#include "headers/gui.h"
#include "helpers/logs/console.h"
#include "headers/widgets.h"
#include "helpers/texture/avatar.h"
#include "helpers/texture/cover.h"
#include "helpers/render/menu_composite.h"
#include "helpers/texture/shadow_texture.h"
#include "helpers/texture/logo.h"
#include "helpers/texture/tab_icons.h"

void c_gui::initialize(ImGuiIO &io, ID3D11Device *device)
{
    fonts::load(io);
    if (!tab_icons::load(device)) app_log::write("Failed to load tab icons");
    if (!avatar::load(device)) app_log::write("Failed to load avatar");
    if (!logo::load(device)) app_log::write("Failed to load logo");
    cover::set_device(device);
    shadow_texture::set_device(device);
    menu_composite::initialize(device);
}

void c_gui::shutdown()
{
    widgets::music_release();
    cover::release();
    shadow_texture::release();
    menu_composite::release();
    logo::release();
    avatar::release();
    tab_icons::release();
}
