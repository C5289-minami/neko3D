// =============================
// DebugUI/DebugUI.cpp
// =============================
#include "AboutDebug/DebugUI.h"
#include "30_Scenes/Base/SceneManager.h"
#include "DxPlus/DxPlus.h"

#include <d3d11.h>
#include <wrl/client.h>
#include "AboutDebug/UiFramebufferScale.h"
#include "DxLib.h"
#include "10_Core/GameContext.h"
#include "10_Core/Camera/Base/Camera.h"

#include "imgui/imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include <cmath>
#include <algorithm>


extern bool g_raise_imgui_viewports;

namespace
{
    ImVec2 MainFramebufferScale(ID3D11DeviceContext* context, const ImDrawData& drawData)
    {
        // The Win32 backend already supplies correct input/display coordinates.
        // Query the actual bound target instead of assuming a window percentage
        // or a fixed graph mode; this also handles runtime size changes.
        using Microsoft::WRL::ComPtr;
        ComPtr<ID3D11RenderTargetView> target;
        context->OMGetRenderTargets(1, target.GetAddressOf(), nullptr);
        if (!target || drawData.DisplaySize.x <= 0.0f || drawData.DisplaySize.y <= 0.0f)
            return drawData.FramebufferScale;
        ComPtr<ID3D11Resource> resource;
        target->GetResource(resource.GetAddressOf());
        ComPtr<ID3D11Texture2D> texture;
        if (!resource || FAILED(resource.As(&texture))) return drawData.FramebufferScale;
        D3D11_TEXTURE2D_DESC textureDesc{};
        D3D11_RENDER_TARGET_VIEW_DESC viewDesc{};
        texture->GetDesc(&textureDesc);
        target->GetDesc(&viewDesc);
        UINT mip = 0;
        if (viewDesc.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2D) mip = viewDesc.Texture2D.MipSlice;
        else if (viewDesc.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2DARRAY) mip = viewDesc.Texture2DArray.MipSlice;
        mip = (std::min)(mip, 31u);
        const auto scale = CalculateUiFramebufferScale(drawData.DisplaySize.x, drawData.DisplaySize.y,
            static_cast<float>((std::max)(1u, textureDesc.Width >> mip)),
            static_cast<float>((std::max)(1u, textureDesc.Height >> mip)));
        return ImVec2(scale.x, scale.y);
    }
}

void DebugUI::Init()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // ===== 日本語フォント追加 =====
    ImGuiIO& io = ImGui::GetIO();
    const bool presentation = SM().IsPresentationMode();
    io.IniFilename = presentation ? nullptr : "./Data/Config/imgui.ini";
    //io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;   // ←これがDocking ON
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    io.Fonts->AddFontFromFileTTF(
        "./Data/Fonts/Noto_Sans_JP/static/NotoSansJP-Regular.ttf", // ここは置いたパスに合わせる
        presentation ? 24.0f : 18.0f,
        nullptr,
        io.Fonts->GetGlyphRangesJapanese()
    );
    // ===========================

    ImGui_ImplWin32_Init(GetMainWindowHandle());
    auto* device = reinterpret_cast<ID3D11Device*>(const_cast<void*>(DxLib::GetUseDirect3D11Device()));
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(const_cast<void*>(DxLib::GetUseDirect3D11DeviceContext()));
    ImGui_ImplDX11_Init(device, context);

    if (!presentation) ImGui::LoadIniSettingsFromDisk("./Data/Config/imgui.ini");
    else DxLib::SetMouseDispFlag(TRUE);
}

void DebugUI::Shutdown()
{
    if (!SM().IsPresentationMode()) ImGui::SaveIniSettingsToDisk("./Data/Config/imgui.ini");
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

void DebugUI::BeginFrame()
{
    ImGui_ImplDX11_NewFrame();

    ImGuiIO& io = ImGui::GetIO();
    const ImGuiConfigFlags configFlags = io.ConfigFlags;
    POINT cursorPosition{};
    if (!DxLib::GetMouseDispFlag() && GetCursorPos(&cursorPosition) &&
        WindowFromPoint(cursorPosition) == DxLib::GetMainWindowHandle())
    {
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    }
    ImGui_ImplWin32_NewFrame();
    io.ConfigFlags = configFlags;
    ImGui::NewFrame();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGuiDockNodeFlags flags = ImGuiDockNodeFlags_PassthruCentralNode;
    ImGui::DockSpaceOverViewport(ImGui::GetID("MainDockSpace"), ImGui::GetMainViewport(), flags);
}

namespace
{
    // ImGuiに渡すときだけVec3を配列に変換する
    bool EditVector3(const char* label, Vec3& value, float speed,
        float minimum = 0.0f, float maximum = 0.0f,
        ImGuiSliderFlags flags = ImGuiSliderFlags_None)
    {
        float components[3] = { value.x, value.y, value.z };
        if (!ImGui::DragFloat3(label, components, speed, minimum, maximum, "%.3f", flags))
            return false;
        value = { components[0], components[1], components[2] };
        return true;
    }
}

void DebugUI::DrawScreenSizeControls()
{
    int width = 0, height = 0;
    if (DxLib::GetWindowSize(&width, &height) < 0) return;
    if (screenSize_[0] == 0 || screenSize_[1] == 0)
    {
        screenSize_[0] = width;
        screenSize_[1] = height;
    }

    ImGui::Separator();
    ImGui::Text(u8"画面サイズ（現在: %d x %d）", width, height);
    const int presets[][2] = { { 960, 540 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 } };
    const char* labels[] = { "960 x 540", "1280 x 720", "1600 x 900", "1920 x 1080" };
    if (ImGui::BeginCombo(u8"プリセット", u8"サイズを選択"))
    {
        for (int i = 0; i < 4; ++i)
        {
            if (ImGui::Selectable(labels[i], screenSize_[0] == presets[i][0] && screenSize_[1] == presets[i][1]))
            {
                screenSize_[0] = presets[i][0];
                screenSize_[1] = presets[i][1];
            }
        }
        ImGui::EndCombo();
    }
    ImGui::InputInt2(u8"幅 / 高さ (px)", screenSize_);
    const bool valid = screenSize_[0] >= 320 && screenSize_[0] <= 7680 &&
        screenSize_[1] >= 180 && screenSize_[1] <= 4320;
    ImGui::BeginDisabled(!valid);
    if (ImGui::Button(u8"画面サイズを適用"))
    {
        screenSizeStatus_ = DxLib::SetWindowSize(screenSize_[0], screenSize_[1]) < 0
            ? u8"画面サイズを変更できませんでした。" : u8"画面サイズを変更しました。";
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(u8"現在のサイズを取得"))
    {
        screenSize_[0] = width;
        screenSize_[1] = height;
        screenSizeStatus_.clear();
    }
    if (!valid) ImGui::TextWrapped(u8"幅は320〜7680、高さは180〜4320で指定してください。");
    ImGui::TextWrapped(u8"ウィンドウの表示サイズを変更します。設定は実行中のみ有効です。");
    if (!screenSizeStatus_.empty()) ImGui::TextWrapped("%s", screenSizeStatus_.c_str());
}


void DebugUI::Draw(GameContext& ctx)
{
    // オプション設定
    {
        ImGui::Begin("Option");
        DrawScreenSizeControls();     // "Option"ウィンドウを開始

        // ゲームシーンの重力を切り替える
        //if (controls.scope == "game")
        //{
        //    bool gravityDisabled = !ctx.IsPlayerGravityEnabled();
        //    if (ImGui::Checkbox(u8"重力を無効化", &gravityDisabled))
        //        ctx.SetPlayerGravityEnabled(!gravityDisabled);
        //}

        // 背景色
        {
            float colors[3] = {
                ctx.GetBgRed() / 255.0f,
                ctx.GetBgGreen() / 255.0f,
                ctx.GetBgBlue() / 255.0f
            };
            if (ImGui::ColorEdit3(u8"背景色", colors))
            {
                ctx.SetBgRed(static_cast<int>(colors[0] * 255.0f));
                ctx.SetBgGreen(static_cast<int>(colors[1] * 255.0f));
                ctx.SetBgBlue(static_cast<int>(colors[2] * 255.0f));
            }
        }

        // フレームレート調節
        {
            int fpsCap = DxPlus::DxWrapper::GetInstance().GetFpsCap();
            ImGui::Text(u8"フレームレート調節");
            ImGui::SameLine();
            if (ImGui::SliderInt("##フレームレート調節", &fpsCap, 30, 480))
            {
                DxPlus::DxWrapper::GetInstance().SetFpsCap(fpsCap);
            }
        }

        ImGui::End();
    }

    /*
    if (controls.scope == "game")
    {
        Player& player = ctx.GetPlayer();
        ImGui::Begin("Lunging Settings");
        float moveSpeed = player.GetLungingMoveSpeed();
        float jumpSpeed = player.GetLungingJumpSpeed();
        if (ImGui::DragFloat(u8"移動速度", &moveSpeed, 10.0f, 0.0f, 5000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp))
            player.SetLungingMoveSpeed(moveSpeed);
        if (ImGui::DragFloat(u8"ジャンプ初速", &jumpSpeed, 10.0f, 0.0f, 5000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp))
            player.SetLungingJumpSpeed(jumpSpeed);
        if (ImGui::Button(u8"初期値に戻す"))
            player.ResetLungingSpeeds();
        ImGui::TextWrapped(u8"移動速度は即時反映、ジャンプ初速は次のLungingから反映されます。");
        ImGui::TextWrapped(u8"設定は実行中のみ有効です。");
        ImGui::End();
    }
    // 必殺ゲージの仮調整
    if (controls.scope == "game")
    {
        ImGui::Begin("Ultimate debug");
        float gauge = ctx.GetPlayerUltimateGauge();
        ImGui::ProgressBar(gauge / Player::UltimateGaugeMax, ImVec2(-1.0f, 0.0f));
        if (ImGui::SliderFloat(u8"仮ゲージ", &gauge, 0.0f, Player::UltimateGaugeMax, "%.0f"))
            ctx.SetPlayerUltimateGauge(gauge);
        if (ImGui::Button(u8"100にする"))
            ctx.SetPlayerUltimateGauge(Player::UltimateGaugeMax);
        ImGui::TextUnformatted(u8"100で右クリック：必殺技 / 発動後は0");
        ImGui::TextUnformatted(u8"増加方法は未定（現在は手動調整）");
        ImGui::End();
    }
    */
   
   
}

void DebugUI::EndFrame()
{
    ImGuiIO& io = ImGui::GetIO();

    auto* context = reinterpret_cast<ID3D11DeviceContext*>(const_cast<void*>(DxLib::GetUseDirect3D11DeviceContext()));

    ID3D11RenderTargetView* oldRTV = nullptr;
    ID3D11DepthStencilView* oldDSV = nullptr;
    D3D11_VIEWPORT oldVP{};
    UINT vpCount = 1;

    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        context->OMGetRenderTargets(1, &oldRTV, &oldDSV);
        context->RSGetViewports(&vpCount, &oldVP);
    }

    // メインウィンドウのImGui描画
    ImGui::Render();
    ImDrawData* mainDrawData = ImGui::GetDrawData();
    if (mainDrawData && mainDrawData->DisplaySize.x > 0.0f && mainDrawData->DisplaySize.y > 0.0f)
    {
        const ImVec2 originalScale = mainDrawData->FramebufferScale;
        mainDrawData->FramebufferScale = MainFramebufferScale(context, *mainDrawData);
        ImGui_ImplDX11_RenderDrawData(mainDrawData);
        // Detached windows have their own swap chains and must retain the
        // platform backend's scale. Never set io.DisplayFramebufferScale.
        mainDrawData->FramebufferScale = originalScale;
    }

    // 外窓
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
    {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();

        // Viewport窓を前面へ（フォーカスは奪わない）
        if (g_raise_imgui_viewports)
        {
            ImGuiPlatformIO& pio = ImGui::GetPlatformIO();
            for (int i = 0; i < pio.Viewports.Size; i++)
            {
                ImGuiViewport* vp = pio.Viewports[i];
                if (vp == ImGui::GetMainViewport()) continue;

                HWND hwnd = (HWND)vp->PlatformHandleRaw;
                if (!hwnd) continue;

                ::ShowWindow(hwnd, SW_SHOWNOACTIVATE);
                ::SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
            g_raise_imgui_viewports = false;
        }

        // 戻す（DxLibが期待するメインターゲットへ）
        context->OMSetRenderTargets(1, &oldRTV, oldDSV);
        context->RSSetViewports(1, &oldVP);

        if (oldRTV) oldRTV->Release();
        if (oldDSV) oldDSV->Release();
    }
}
