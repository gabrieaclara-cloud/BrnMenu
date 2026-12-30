#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include "memory.hpp"
#include "auth.hpp"
#include "cheat.hpp"
#include "menu.hpp"
#include "offsets.hpp"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device*           g_device = nullptr;
static ID3D11DeviceContext*    g_ctx    = nullptr;
static IDXGISwapChain*         g_swap   = nullptr;
static ID3D11RenderTargetView* g_rtv    = nullptr;

static HWND  g_hwnd = nullptr;
static bool  g_show_menu = true;

static Cheat g_cheat;
static AuthResult g_auth;

static bool create_device(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL fl;
    if (D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION,
            &sd, &g_swap, &g_device, &fl, &g_ctx) != S_OK)
        return false;

    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    if (back) {
        g_device->CreateRenderTargetView(back, nullptr, &g_rtv);
        back->Release();
    }
    return true;
}

static void cleanup_device() {
    if (g_rtv)    { g_rtv->Release();    g_rtv = nullptr; }
    if (g_swap)   { g_swap->Release();   g_swap = nullptr; }
    if (g_ctx)    { g_ctx->Release();    g_ctx = nullptr; }
    if (g_device) { g_device->Release(); g_device = nullptr; }
}

static LRESULT WINAPI wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return true;
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProc(hwnd, msg, wp, lp);
}

static void set_clickthrough(bool through) {
    LONG_PTR ex = GetWindowLongPtrW(g_hwnd, GWL_EXSTYLE);
    if (through) ex |= WS_EX_TRANSPARENT;
    else         ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongPtrW(g_hwnd, GWL_EXSTYLE, ex);
    SetWindowPos(g_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

// ---- caixas de teste (independem de offset) ----
static void draw_debug_boxes(int sw, int sh) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImU32 red = IM_COL32(255, 60, 60, 255);
    ImU32 green = IM_COL32(60, 255, 100, 255);

    // centro
    float cx = sw * 0.5f, cy = sh * 0.5f;
    dl->AddRect(ImVec2(cx - 40, cy - 80), ImVec2(cx + 40, cy + 80), red, 0.0f, 0, 2.0f);
    dl->AddText(ImVec2(cx - 35, cy - 100), red, "BRN TEST CENTER");

    // esquerda
    dl->AddRect(ImVec2(sw * 0.15f, sh * 0.3f), ImVec2(sw * 0.15f + 60, sh * 0.3f + 120), green, 0.0f, 0, 2.0f);
    dl->AddText(ImVec2(sw * 0.15f, sh * 0.3f - 18), green, "TEST LEFT");

    // direita
    dl->AddRect(ImVec2(sw * 0.8f, sh * 0.3f), ImVec2(sw * 0.8f + 60, sh * 0.3f + 120), green, 0.0f, 0, 2.0f);
    dl->AddText(ImVec2(sw * 0.8f, sh * 0.3f - 18), green, "TEST RIGHT");
}

// ---- desenho do ESP real ----
static void draw_esp(int sw, int sh) {
    ImDrawList* dl = ImGui::GetForegroundDrawList();

    std::lock_guard<std::mutex> lk(g_cheat.mtx);
    for (const auto& p : g_cheat.players) {
        if (p.addr == 0) continue;
        if (g_cheat.cfg.team_check && p.team == g_cheat.local_team) continue;

        Vec2 head2, foot2;
        Vec3 foot_world = p.pos;
        foot_world.z -= 70.0f;

        if (!g_cheat.world_to_screen(p.head, head2, sw, sh)) continue;
        if (!g_cheat.world_to_screen(foot_world, foot2, sw, sh)) continue;

        float box_h = foot2.y - head2.y;
        if (box_h <= 0) continue;
        float box_w = box_h * 0.45f;

        float x = head2.x - box_w * 0.5f;
        float y = head2.y;

        ImU32 col = IM_COL32(
            (int)(g_cheat.cfg.color[0] * 255),
            (int)(g_cheat.cfg.color[1] * 255),
            (int)(g_cheat.cfg.color[2] * 255),
            255);

        if (g_cheat.cfg.esp_box) {
            dl->AddRect(ImVec2(x, y), ImVec2(x + box_w, y + box_h), col, 0.0f, 0, g_cheat.cfg.esp_thickness);
        }

        if (g_cheat.cfg.esp_health) {
            float hf = (float)p.health / 100.0f;
            if (hf > 1.0f) hf = 1.0f;
            float bar_x = x - 5.0f;
            dl->AddRectFilled(ImVec2(bar_x, y), ImVec2(bar_x + 2.0f, y + box_h), IM_COL32(0,0,0,160));
            dl->AddRectFilled(ImVec2(bar_x, y + box_h * (1.0f - hf)), ImVec2(bar_x + 2.0f, y + box_h),
                              IM_COL32(0, 255, 0, 255));
        }

        if (g_cheat.cfg.esp_name && !p.name.empty()) {
            dl->AddText(ImVec2(x, y - 14.0f), col, p.name.c_str());
        }

        if (g_cheat.cfg.esp_distance) {
            float d = Cheat::dist(g_cheat.local_pos, p.pos);
            char buf[32];
            snprintf(buf, sizeof(buf), "[%.0fm]", d);
            dl->AddText(ImVec2(x, y + box_h + 2.0f), col, buf);
        }
    }
}

static void cheat_thread() {
    while (true) {
        if (!g_cheat.attached) {
            g_cheat.attach(offsets::game_module);
        }
        if (g_cheat.attached) {
            g_cheat.update();

            if (g_cheat.cfg.aim_enable &&
                (GetAsyncKeyState(g_cheat.cfg.aim_key) & 0x8000)) {

                std::lock_guard<std::mutex> lk(g_cheat.mtx);
                int sw = GetSystemMetrics(SM_CXSCREEN);
                int sh = GetSystemMetrics(SM_CYSCREEN);

                Player* best = nullptr;
                float best_fov = g_cheat.cfg.aim_fov;

                for (auto& p : g_cheat.players) {
                    if (g_cheat.cfg.team_check && p.team == g_cheat.local_team) continue;
                    if (Cheat::dist(g_cheat.local_pos, p.pos) > g_cheat.cfg.aim_max_dist) continue;

                    Vec2 s;
                    if (!g_cheat.world_to_screen(p.head, s, sw, sh)) continue;

                    float dx = s.x - (sw * 0.5f);
                    float dy = s.y - (sh * 0.5f);
                    float fov = sqrtf(dx*dx + dy*dy);
                    if (fov < best_fov) {
                        best_fov = fov;
                        best = &p;
                    }
                }

                if (best) {
                    Vec2 s;
                    if (g_cheat.world_to_screen(best->head, s, sw, sh)) {
                        POINT cur{};
                        GetCursorPos(&cur);

                        float smooth = g_cheat.cfg.aim_smooth;
                        if (smooth < 1.0f) smooth = 1.0f;

                        float move_x = (s.x - cur.x) / smooth;
                        float move_y = (s.y - cur.y) / smooth;

                        mouse_event(MOUSEEVENTF_MOVE, (int)move_x, (int)move_y, 0, 0);
                    }
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

int WINAPI WinMain(HINSTANCE hinst, HINSTANCE, LPSTR, int) {
    offsets::load();

    g_auth.valid = true;
    g_auth.message = "auth disabled (dev build)";
    g_auth.plan = "dev";
    g_auth.days_left = 0;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hinst;
    wc.lpszClassName = L"BrnMenuClass";
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);

    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_LAYERED,
        wc.lpszClassName, L"Brn Menu",
        WS_POPUP,
        0, 0, sw, sh,
        nullptr, nullptr, hinst, nullptr);

    SetLayeredWindowAttributes(g_hwnd, RGB(0,0,0), 0, LWA_COLORKEY);
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    if (!create_device(g_hwnd)) {
        MessageBoxA(nullptr, "Brn Menu: falha ao criar DirectX.", "Brn Menu", MB_ICONERROR);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_device, g_ctx);

    std::thread cheat_t(cheat_thread);
    cheat_t.detach();

    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) running = false;
        }

        if (GetAsyncKeyState(VK_INSERT) & 1) {
            g_show_menu = !g_show_menu;
            set_clickthrough(!g_show_menu);
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (g_show_menu) draw_menu(g_cheat, g_auth);
        
        // desenha os testes sempre
        draw_debug_boxes(sw, sh);
        if (g_cheat.attached) draw_esp(sw, sh);

        ImGui::Render();
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        const float clear[4] = { 0, 0, 0, 0 };
        g_ctx->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_swap->Present(0, 0);
        Sleep(16);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    cleanup_device();
    DestroyWindow(g_hwnd);
    UnregisterClassW(wc.lpszClassName, hinst);
    return 0;
}
