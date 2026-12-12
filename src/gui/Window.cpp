#include "gui/Window.h"

#include "gui/Theme.h"
#include "gui/resources/Resource.h"

#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <algorithm>
#include <utility>

#include <windowsx.h>

using Microsoft::WRL::ComPtr;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

namespace {
    constexpr UINT_PTR kTimerId = 1;
}

CWindow::~CWindow() {
    if (m_imguiReady) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }

    if (m_window) {
        SetWindowLongPtrW(m_window, GWLP_USERDATA, 0);
        DestroyWindow(m_window);
    }
}

bool CWindow::Create(const wchar_t* pTitle, int width, int height) {
    m_designWidth = width;
    m_designHeight = height;

    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof windowClass;
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APP));
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = L"SsdFlashIdWindow";
    RegisterClassExW(&windowClass);

    const HMONITOR monitor = MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info = {};
    info.cbSize = sizeof info;
    GetMonitorInfoW(monitor, &info);
    const float scale = FitScale(ImGui_ImplWin32_GetDpiScaleForMonitor(monitor), monitor);
    m_width = static_cast<int>(width * scale);
    m_height = static_cast<int>(height * scale);
    const int left = (info.rcWork.left + info.rcWork.right - m_width) / 2;
    const int top = (info.rcWork.top + info.rcWork.bottom - m_height) / 2;

    m_window = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_APPWINDOW, windowClass.lpszClassName, pTitle, WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, left, top, m_width, m_height, nullptr, nullptr, instance, this);
    if (!m_window || !CreateDevice() || !CreateSurface()) {
        return false;
    }

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplWin32_Init(m_window);
    ImGui_ImplDX11_Init(m_device.Get(), m_context.Get());
    m_imguiReady = true;

    pTheme->LoadFonts();
    pTheme->Apply(scale);

    ShowWindow(m_window, SW_SHOWNORMAL);
    return true;
}

float CWindow::FitScale(float scale, HMONITOR monitor) const {
    MONITORINFO info = {};
    info.cbSize = sizeof info;
    GetMonitorInfoW(monitor, &info);
    const float horizontal = static_cast<float>(info.rcWork.right - info.rcWork.left) / static_cast<float>(m_designWidth);
    const float vertical = static_cast<float>(info.rcWork.bottom - info.rcWork.top) / static_cast<float>(m_designHeight);
    return std::min({scale, horizontal, vertical});
}

bool CWindow::CreateDevice() {
    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_0
    };

    for (const D3D_DRIVER_TYPE type : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) { // WARP works without a video driver
        const HRESULT result = D3D11CreateDevice(nullptr, type, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, levels, 2, D3D11_SDK_VERSION,
            m_device.ReleaseAndGetAddressOf(), nullptr, m_context.ReleaseAndGetAddressOf());
        if (SUCCEEDED(result)) {
            return true;
        }
    }
    return false;
}

bool CWindow::CreateSurface() {
    DXGI_SWAP_CHAIN_DESC1 description = {};
    description.Width = static_cast<UINT>(m_width);
    description.Height = static_cast<UINT>(m_height);
    description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 2;
    description.Scaling = DXGI_SCALING_STRETCH;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED; // transparent corners

    ComPtr<IDXGIDevice> dxgiDevice;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    const bool created = SUCCEEDED(m_device.As(&dxgiDevice))
        && SUCCEEDED(dxgiDevice->GetAdapter(adapter.GetAddressOf()))
        && SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf())))
        && SUCCEEDED(factory->CreateSwapChainForComposition(m_device.Get(), &description, nullptr, m_swapChain.GetAddressOf()))
        && SUCCEEDED(DCompositionCreateDevice(dxgiDevice.Get(), IID_PPV_ARGS(m_composition.GetAddressOf())))
        && SUCCEEDED(m_composition->CreateTargetForHwnd(m_window, TRUE, m_compositionTarget.GetAddressOf()))
        && SUCCEEDED(m_composition->CreateVisual(m_visual.GetAddressOf()));
    if (!created) {
        return false;
    }

    m_visual->SetContent(m_swapChain.Get());
    m_compositionTarget->SetRoot(m_visual.Get());
    m_composition->Commit();
    CreateTarget();
    return true;
}

void CWindow::CreateTarget() {
    ComPtr<ID3D11Texture2D> buffer;
    if (SUCCEEDED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(buffer.GetAddressOf())))) {
        m_device->CreateRenderTargetView(buffer.Get(), nullptr, m_target.ReleaseAndGetAddressOf());
    }
}

void CWindow::Run(std::function<void()> draw) {
    m_draw = std::move(draw);
    m_running = true;
    Refresh();
    while (m_running) {
        if (m_frames == 0) {
            WaitMessage(); // an idle window uses no CPU
        }

        MSG message = {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            m_running = m_running && message.message != WM_QUIT;
            Refresh();
        }

        if (!m_running) {
            break;
        }

        if (IsIconic(m_window)) {
            m_frames = 0;
            continue;
        }

        --m_frames;
        DrawFrame();
        RunActions();
    }
}

void CWindow::RunActions() {
    const std::vector<std::function<void()>> actions = std::exchange(m_actions, {});
    for (const auto& action : actions) {
        action();
        Refresh();
    }
}

void CWindow::DrawFrame() {
    if (m_resized) {
        m_resized = false;
        m_target.Reset();
        m_swapChain->ResizeBuffers(0, static_cast<UINT>(m_width), static_cast<UINT>(m_height), DXGI_FORMAT_UNKNOWN, 0);
        CreateTarget();
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    m_draw();
    ImGui::Render();

    if (m_target) {
        const float clear[4] = {
            0.0f,
            0.0f,
            0.0f,
            0.0f
        };

        m_context->OMSetRenderTargets(1, m_target.GetAddressOf(), nullptr);
        m_context->ClearRenderTargetView(m_target.Get(), clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    m_swapChain->Present(1, 0);
}

void CWindow::Every(unsigned milliseconds, std::function<void()> action) {
    m_timer = std::move(action);
    SetTimer(m_window, kTimerId, milliseconds, nullptr);
}

void CWindow::Wake() const {
    PostMessageW(m_window, WM_NULL, 0, 0);
}

void CWindow::Close() const {
    PostMessageW(m_window, WM_CLOSE, 0, 0);
}

LRESULT CALLBACK CWindow::WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE) {
        auto* pCreate = reinterpret_cast<CREATESTRUCTW*>(lParam);
        auto* pSelf = static_cast<CWindow*>(pCreate->lpCreateParams);
        pSelf->m_window = window;
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pSelf));
    }

    auto* pSelf = reinterpret_cast<CWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return pSelf ? pSelf->OnMessage(message, wParam, lParam) : DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (m_imguiReady && ImGui_ImplWin32_WndProcHandler(m_window, message, wParam, lParam)) {
        return 1;
    }

    switch (message) {
        case WM_NCHITTEST: {
            POINT point = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(m_window, &point);
            const bool inStrip = point.y < m_dragHeight && point.x < m_width - m_dragRight;
            return inStrip ? HTCAPTION : HTCLIENT;
        }
        case WM_DPICHANGED: {
            const auto* pRect = reinterpret_cast<const RECT*>(lParam);
            const float scale = FitScale(static_cast<float>(HIWORD(wParam)) / 96.0f, MonitorFromRect(pRect, MONITOR_DEFAULTTONEAREST));
            m_width = static_cast<int>(m_designWidth * scale);
            m_height = static_cast<int>(m_designHeight * scale);
            m_resized = true;
            pTheme->Apply(scale);
            SetWindowPos(m_window, nullptr, pRect->left, pRect->top, m_width, m_height, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_TIMER: {
            if (wParam == kTimerId && m_timer && !IsIconic(m_window)) {
                m_timer();
            }
            return 0;
        }
        case WM_ERASEBKGND: {
            return 1;
        }
        case WM_CLOSE: {
            ShowWindow(m_window, SW_HIDE); // a running drive command may need a moment to finish
            PostQuitMessage(0);
            return 0;
        }
        default: {
            return DefWindowProcW(m_window, message, wParam, lParam);
        }
    }
}
