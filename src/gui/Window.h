#pragma once

#include "platform/WinHandle.h"

#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <wrl/client.h>

#include <functional>
#include <vector>

class CWindow { // frameless window of a fixed size with rounded corners, drawn by ImGui
public:
    CWindow() = default;
    ~CWindow();

    CWindow(const CWindow&) = delete;
    CWindow& operator=(const CWindow&) = delete;

    bool Create(const wchar_t* pTitle, int width, int height);
    void Run(std::function<void()> draw); // returns when the window is closed

    void Refresh() { // draw several more frames without user input
        m_frames = kSettleFrames;
    }

    void Post(std::function<void()> action) { // runs between frames, may show a modal dialog
        m_actions.push_back(std::move(action));
    }

    void SetDragArea(float height, float right) { // the window is moved by its top strip
        m_dragHeight = static_cast<int>(height);
        m_dragRight = static_cast<int>(right);
    }

    void Every(unsigned milliseconds, std::function<void()> action);
    void Wake() const;  // may be called from any thread
    void Close() const; // ends the program

    HWND Handle() const {
        return m_window;
    }

    ID3D11Device* Device() const {
        return m_device.Get();
    }

private:
    static constexpr int kSettleFrames = 3;

    static LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam);

    float FitScale(float scale, HMONITOR monitor) const;
    bool CreateDevice();
    bool CreateSurface();
    void CreateTarget();
    void DrawFrame();
    void RunActions();

    HWND m_window = nullptr;
    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_context;
    Microsoft::WRL::ComPtr<IDXGISwapChain1> m_swapChain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_target;
    Microsoft::WRL::ComPtr<IDCompositionDevice> m_composition;
    Microsoft::WRL::ComPtr<IDCompositionTarget> m_compositionTarget;
    Microsoft::WRL::ComPtr<IDCompositionVisual> m_visual;

    std::function<void()> m_draw;
    std::function<void()> m_timer;
    std::vector<std::function<void()>> m_actions;
    int m_designWidth = 0, m_designHeight = 0;
    int m_width = 0, m_height = 0;
    int m_dragHeight = 0, m_dragRight = 0;
    int m_frames = 0;
    bool m_resized = false;
    bool m_running = false;
    bool m_imguiReady = false;
};
