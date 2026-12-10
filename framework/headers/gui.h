#pragma once
struct ImGuiIO;
struct ImDrawData;
struct ID3D11Device;

class c_gui
{
    public:
        void initialize(ImGuiIO &io, ID3D11Device *device);
        void pages(bool interactive = true);
        void draw();
        void render(ImDrawData *data);
        void shutdown();

    private:
        float menu_progress = 1.0f;
        float menu_scale = 1.0f;
};
