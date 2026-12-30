#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <shellapi.h>
#include <thread>
#include <chrono>
#include <string>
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
#pragma comment(lib, "shell32.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device*           g_device = nullptr;
static ID3D11DeviceContext*    g_ctx    = nullptr;
static IDXGISwapChain*         g_swap   = nullptr;
static ID3D11RenderTargetView* g_rtv    = nullptr;

static HWND  g_hwnd = nullptr;
static bool  g_show_menu = true;

static Cheat g_cheat;
static AuthResult g_auth;

// ---------------- D3D11 ----------------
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

// ---------------- WNDPROC ----------------
static LRESULT WINAPI wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return true;
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProc(hwnd, msg, wp, lp);
}

// ---------------- cheats thread ----------------
static void cheat_thread() {
    while (true) {
        if (!g_cheat.attached) {
            g_cheat.attach(offsets::game_module);
        }
        if (g_cheat.attached) {
            g_cheat.update();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// ---------------- main ----------------
int WINAPI WinMain(HINSTANCE hinst, HINSTANCE, LPSTR, int) {
    // 1) auth ANTES de qualquer cheat
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::string key;
    if (argv && argc >= 2) {
        char buf[256]{};
        WideCharToMultiByte(CP_UTF8, 0, argv[1], -1, buf, sizeof(buf), nullptr, nullptr);
        key = buf;
        LocalFree(argv);
    }

    if (key.empty()) {
        MessageBoxA(nullptr,
            "Brn Menu: passe a key como argumento.\nEx: BrnMenu.exe BRN-XXXX-XXXX",
            "Brn Menu", MB_ICONERROR);
        return 1;
    }

    Auth auth;
    g_auth = auth.validate(key);
    if (!g_auth.valid) {
        std::string msg = "Brn Menu: key invalida ou expirada.\n" + g_auth.message;
        MessageBoxA(nullptr, msg.c_str(), "Brn Menu", MB_ICONERROR);
        return 1;
    }

    // 2) janela overlay layered + transparente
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
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED,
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

    // 3) ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_device, g_ctx);

    // 4) thread de cheat
    std::thread cheat_t(cheat_thread);
    cheat_t.detach();

    // 5) loop de render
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
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (g_show_menu) draw_menu(g_cheat, g_auth);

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
