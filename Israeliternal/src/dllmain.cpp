#include "common.hpp"
#include <d3d11.h>
#include <dxgi.h>
#include <MinHook.h>
#include <external/imgui/backends/imgui_impl_win32.h>
#include <external/imgui/backends/imgui_impl_dx11.h>

#include "updater/Updater.hpp"
#include "core/engine/Engine.hpp"
#include "gui/frontend/esp/Esp.hpp"
#include "gui/frontend/menu/Menu.hpp"
#include "gui/frontend/overlays/Overlays.hpp"
#include "keys/KeyScreen.hpp"
#include "keys/KeySystem.hpp"
#include <external/exception.hpp>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {
    HMODULE                 g_hModule       = nullptr;
    ID3D11Device*           g_device        = nullptr;
    ID3D11DeviceContext*    g_context       = nullptr;
    ID3D11RenderTargetView* g_rtv           = nullptr;
    HWND                    g_hwnd          = nullptr;
    WNDPROC                 g_oWndProc      = nullptr;

    bool                    g_imgui_init    = false;
    bool                    g_menu_open     = false;
    bool                    g_should_unload = false;

    using PresentFn       = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
    using ResizeBuffersFn = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

    PresentFn       oPresent       = nullptr;
    ResizeBuffersFn oResizeBuffers = nullptr;

    void CreateRTV(IDXGISwapChain* pSwapChain) {
        ID3D11Texture2D* pBackBuffer = nullptr;
        if (SUCCEEDED(pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer)) && pBackBuffer) {
            g_device->CreateRenderTargetView(pBackBuffer, nullptr, &g_rtv);
            pBackBuffer->Release();
        }
    }

    LRESULT CALLBACK hkWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (g_imgui_init && (g_menu_open || !KeyScreen::IsAuthenticated())) {
            if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
                return TRUE;

            ImGuiIO& io = ImGui::GetIO();
            if (io.WantCaptureMouse || io.WantCaptureKeyboard) {
                switch (msg) {
                case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
                case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
                case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MBUTTONDBLCLK:
                case WM_MOUSEWHEEL:  case WM_MOUSEMOVE:
                case WM_KEYDOWN:     case WM_KEYUP:     case WM_CHAR:
                    return TRUE;
                }
            }
        }
        return CallWindowProcA(g_oWndProc, hWnd, msg, wParam, lParam);
    }

    HRESULT __stdcall hkPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) {
        if (g_should_unload)
            return oPresent(pSwapChain, SyncInterval, Flags);

        if (!g_imgui_init) {
            if (SUCCEEDED(pSwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&g_device)) && g_device) {
                g_device->GetImmediateContext(&g_context);
                DXGI_SWAP_CHAIN_DESC sd{};
                pSwapChain->GetDesc(&sd);
                g_hwnd = sd.OutputWindow;

                CreateRTV(pSwapChain);

                ImGui::CreateContext();
                ImGui::StyleColorsDark();
                ImGuiIO& io = ImGui::GetIO();
                io.IniFilename = nullptr;
                io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

                ImGui_ImplWin32_Init(g_hwnd);
                ImGui_ImplDX11_Init(g_device, g_context);

                Menu::Init();
                Esp::Init();
                Overlays::Init();

                ImGui_ImplDX11_InvalidateDeviceObjects();
                ImGui_ImplDX11_CreateDeviceObjects();

                if (g_hwnd)
                    g_oWndProc = (WNDPROC)SetWindowLongPtrA(g_hwnd, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

                g_imgui_init = true;
                LOGF(INFO, "Internal DX11 ImGui initialized! hwnd=0x{:X} rtv=0x{:X}", (uintptr_t)g_hwnd, (uintptr_t)g_rtv);
            } else {
                return oPresent(pSwapChain, SyncInterval, Flags);
            }
        }

        // Toggle menu with INSERT or RSHIFT; unload with END
        static bool was_holding = false;
        bool pressed_insert = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
        bool pressed_rshift = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0;
        bool pressed_end    = (GetAsyncKeyState(VK_END) & 0x8000) != 0;

        if (!was_holding && (pressed_insert || pressed_rshift)) {
            g_menu_open = !g_menu_open;
            std::thread([]() { Config::Write(); }).detach();
        }
        was_holding = pressed_insert || pressed_rshift;

        if (pressed_end) {
            g_should_unload = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        bool ui_active = (g_menu_open || !KeyScreen::IsAuthenticated());
        ImGui::GetIO().MouseDrawCursor = ui_active;
        if (ui_active)
            ClipCursor(nullptr);

        if (!KeyScreen::IsAuthenticated()) {
            KeyScreen::Render();
        } else {
            if (Keys::SecondsRemaining() == 0) {
                g_should_unload = true;
            } else {
                Esp::Render();
                Overlays::Render();
                Menu::RenderStartupHelp();
                if (g_menu_open)
                    Menu::Render();
            }
        }

        ImGui::Render();
        if (g_rtv) {
            g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        }

        return oPresent(pSwapChain, SyncInterval, Flags);
    }

    HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags) {
        if (g_rtv) {
            g_rtv->Release();
            g_rtv = nullptr;
        }
        HRESULT hr = oResizeBuffers(pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
        if (SUCCEEDED(hr) && g_device)
            CreateRTV(pSwapChain);
        return hr;
    }

    bool HookDX11() {
        WNDCLASSEXA wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = DefWindowProcA;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.lpszClassName = "DummyDX11Class";
        RegisterClassExA(&wc);

        HWND dummy_hwnd = CreateWindowExA(0, wc.lpszClassName, "Dummy", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
        if (!dummy_hwnd) {
            UnregisterClassA(wc.lpszClassName, wc.hInstance);
            return false;
        }

        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = 1;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = dummy_hwnd;
        sd.SampleDesc.Count = 1;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        IDXGISwapChain* pSwapChain = nullptr;
        ID3D11Device* pDevice = nullptr;
        ID3D11DeviceContext* pContext = nullptr;
        D3D_FEATURE_LEVEL featureLevel;

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION,
            &sd, &pSwapChain, &pDevice, &featureLevel, &pContext
        );

        if (FAILED(hr) || !pSwapChain) {
            DestroyWindow(dummy_hwnd);
            UnregisterClassA(wc.lpszClassName, wc.hInstance);
            return false;
        }

        void** vtable = *reinterpret_cast<void***>(pSwapChain);
        void* pPresentAddr       = vtable[8];
        void* pResizeBuffersAddr = vtable[13];

        pSwapChain->Release();
        pDevice->Release();
        pContext->Release();
        DestroyWindow(dummy_hwnd);
        UnregisterClassA(wc.lpszClassName, wc.hInstance);

        if (MH_Initialize() != MH_OK)
            return false;

        if (MH_CreateHook(pPresentAddr, &hkPresent, reinterpret_cast<void**>(&oPresent)) != MH_OK)
            return false;
        if (MH_CreateHook(pResizeBuffersAddr, &hkResizeBuffers, reinterpret_cast<void**>(&oResizeBuffers)) != MH_OK)
            return false;

        if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK)
            return false;

        return true;
    }

    DWORD WINAPI MainThread(LPVOID lpParam) {
        AllocConsole();
        FILE* fDummy = nullptr;
        freopen_s(&fDummy, "CONOUT$", "w", stdout);
        freopen_s(&fDummy, "CONOUT$", "w", stderr);

        c_exception_handler::setup();
        LogHelper::Init();

        LOGF(INFO, "Compiled {}, Welcome to israeli cheeto (Internal)!", __TIMESTAMP__);

        if (!Updater::Init() || !Updater::Process()) {
            LOGF(WARNING, "Updater failed to verify status");
        }

        if (!Engine::Init()) {
            LOGF(FATAL, "Engine failed to initialize");
            MessageBoxA(nullptr, "Engine::Init() failed! Check log.txt", "israeli cheeto", MB_ICONERROR);
            FreeLibraryAndExitThread(g_hModule, 0);
            return 0;
        }

        if (!HookDX11()) {
            LOGF(FATAL, "Failed to hook DX11 SwapChain");
            MessageBoxA(nullptr, "HookDX11() failed! Are you using DX11 (not -vulkan)?", "israeli cheeto", MB_ICONERROR);
            FreeLibraryAndExitThread(g_hModule, 0);
            return 0;
        }
        LOGF(INFO, "HookDX11 succeeded, waiting for Present...");

        while (!g_should_unload) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();

        if (g_oWndProc && g_hwnd)
            SetWindowLongPtrA(g_hwnd, GWLP_WNDPROC, (LONG_PTR)g_oWndProc);

        if (g_imgui_init) {
            ImGui_ImplDX11_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
        }
        if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
        if (g_context) { g_context->Release(); g_context = nullptr; }
        if (g_device) { g_device->Release(); g_device = nullptr; }

        LogHelper::Destroy();
        FreeLibraryAndExitThread(g_hModule, 0);
        return 0;
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
        if (hThread)
            CloseHandle(hThread);
    }
    return TRUE;
}
