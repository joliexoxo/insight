#define IMGUI_DEFINE_MATH_OPERATORS
#include "helpers/render/menu_composite.h"
#include "helpers/animation/menu_transition.h"
#include "imgui/backend/imgui_impl_dx11.h"
#include "imgui/imgui.h"
#include "settings/color.h"
#include <d3d11.h>

namespace menu_composite
{
    namespace
    {
        ID3D11Device *device = nullptr;
        ID3D11Texture2D *texture = nullptr;
        ID3D11RenderTargetView *target = nullptr;
        ID3D11ShaderResourceView *view = nullptr;
        int width = 0, height = 0;

        void release_target()
        {
            if (view) view->Release();
            if (target) target->Release();
            if (texture) texture->Release();
            view = nullptr;
            target = nullptr;
            texture = nullptr;
            width = height = 0;
        }

        bool ensure_target(int w, int h)
        {
            if (texture && width == w && height == h) return true;
            release_target();
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width = static_cast<UINT>(w);
            desc.Height = static_cast<UINT>(h);
            desc.MipLevels = desc.ArraySize = 1;
            desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.Usage = D3D11_USAGE_DEFAULT;
            desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(device->CreateTexture2D(&desc, nullptr, &texture)) || FAILED(device->CreateRenderTargetView(texture, nullptr, &target)) || FAILED(device->CreateShaderResourceView(texture, nullptr, &view)))
            {
                release_target();
                return false;
            }
            width = w;
            height = h;
            return true;
        }

        void configure(ImDrawData &output, const ImDrawData &input)
        {
            output.Valid = true;
            output.DisplayPos = input.DisplayPos;
            output.DisplaySize = input.DisplaySize;
            output.FramebufferScale = input.FramebufferScale;
            output.OwnerViewport = input.OwnerViewport;
        }
    }

    void initialize(ID3D11Device *value)
    {
        device = value;
    }

    void render(ImDrawData *data)
    {
        const int w = static_cast<int>(data->DisplaySize.x * data->FramebufferScale.x);
        const int h = static_cast<int>(data->DisplaySize.y * data->FramebufferScale.y);
        if (animation::menu_lists.empty() || !device || w <= 0 || h <= 0 || !ensure_target(w, h))
        {
            ImGui_ImplDX11_RenderDrawData(data);
            return;
        }

        ImDrawData before, menu, after;
        configure(before, *data);
        configure(menu, *data);
        configure(after, *data);
        bool reached = false;
        for (ImDrawList *list : data->CmdLists)
        {
            const bool in_menu = animation::menu_lists.count(list) != 0;
            reached |= in_menu;
            (in_menu ? menu : reached ? after : before).AddDrawList(list);
        }

        ID3D11DeviceContext *context = nullptr;
        device->GetImmediateContext(&context);
        ID3D11RenderTargetView *previous = nullptr;
        ID3D11DepthStencilView *depth = nullptr;
        context->OMGetRenderTargets(1, &previous, &depth);

        ImGui_ImplDX11_RenderDrawData(&before);

        const ImVec4 background = ImGui::ColorConvertU32ToFloat4(color::window_background);
        const float clear[4] = {background.x, background.y, background.z, 0.0f};
        context->OMSetRenderTargets(1, &target, nullptr);
        context->ClearRenderTargetView(target, clear);
        ImGui_ImplDX11_RenderDrawData(&menu);
        context->OMSetRenderTargets(1, &previous, depth);

        ImDrawList composite(ImGui::GetDrawListSharedData());
        composite._ResetForNewFrame();
        composite.PushClipRect(data->DisplayPos, data->DisplayPos + data->DisplaySize);
        const auto transform = [](const ImVec2 &p) { return animation::menu_center + (p - animation::menu_center) * animation::menu_scale; };
        composite.AddImage(reinterpret_cast<ImTextureID>(view), transform(data->DisplayPos), transform(data->DisplayPos + data->DisplaySize), ImVec2(0, 0), ImVec2(1, 1), ImGui::GetColorU32(ImVec4(1, 1, 1, animation::menu_alpha)));
        composite.PopClipRect();
        ImDrawData composite_data;
        configure(composite_data, *data);
        composite_data.AddDrawList(&composite);
        ImGui_ImplDX11_RenderDrawData(&composite_data);

        ImGui_ImplDX11_RenderDrawData(&after);

        if (previous) previous->Release();
        if (depth) depth->Release();
        context->Release();
    }

    void release()
    {
        release_target();
        device = nullptr;
    }
}
