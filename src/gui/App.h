#pragma once

#include "gui/Dropdown.h"
#include "gui/Image.h"
#include "gui/Window.h"
#include "gui/Worker.h"
#include "gui/pages/Page.h"

#include <memory>
#include <mutex>

class CApp {
public:
    static constexpr int kWidth = 980;
    static constexpr int kHeight = 560;

    explicit CApp(CWindow* pWindow);

    void Draw();

private:
    void Rescan();
    void ReadFlash();
    void RefreshHealth(); // every 5 seconds
    void ApplyHealth(const std::string& path, SHealthData data);
    void SelectDrive(size_t index);
    void SaveReport();
    void RestartElevated();
    std::function<void()> WakeUp() const;

    void DrawSidebar();
    void DrawDrive(size_t index);
    void DrawContent();
    void DrawHeader(const SDriveState* pState);
    void DrawLanguage();
    static void DrawStats(const SDriveReport& report);
    void DrawToolbar(const SDriveState& state);
    void DrawControllers(const SDriveReport& report);
    void DrawTabs();
    static std::string Subtitle(const SDriveState& state);

    CWindow* m_pWindow;
    CImage m_logo;
    CDropdown m_languages{"languages"};
    CDropdown m_controllers{"controllers"};
    std::vector<std::unique_ptr<CPage>> m_pages;
    size_t m_page = 0;

    std::vector<SDriveState> m_drives;
    size_t m_selected = 0;
    EFamily m_family = EFamily::Unknown; // chosen by hand, Unknown = detect
    std::string m_status; // result of the last action
    bool m_elevated;
    bool m_reading = false;

    std::mutex m_driveLock; // commands of two jobs must not mix
    CWorker m_worker;       // scanning and reading
    CWorker m_healthWorker; // does not block the buttons
};
