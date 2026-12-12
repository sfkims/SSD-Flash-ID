#include "gui/App.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "controller/ControllerList.h"
#include "gui/Flag.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "gui/pages/FlashPage.h"
#include "gui/pages/InfoPage.h"
#include "gui/pages/LogPage.h"
#include "gui/pages/SmartPage.h"
#include "gui/resources/Resource.h"
#include "platform/WinText.h"
#include "report/Report.h"

#include <commdlg.h>

#include <filesystem>
#include <fstream>

namespace {
    constexpr unsigned kHealthInterval = 5000;
    constexpr float kSidebarWidth = 232.0f;
    constexpr float kTopButton = 32.0f;
}

CApp::CApp(CWindow* pWindow) : m_pWindow(pWindow), m_logo(pWindow->Device(), IDR_LOGO), m_elevated(pPlatform->IsElevated()) {
    m_pages.push_back(std::make_unique<CFlashPage>());
    m_pages.push_back(std::make_unique<CInfoPage>());
    m_pages.push_back(std::make_unique<CSmartPage>());
    m_pages.push_back(std::make_unique<CLogPage>());

    Rescan();
    m_pWindow->Every(kHealthInterval, [this] {
        RefreshHealth();
    });
}

std::function<void()> CApp::WakeUp() const {
    return [pWindow = m_pWindow] {
        pWindow->Wake();
    };
}

void CApp::Rescan() {
    const auto job = [this]() -> CWorker::Completion {
        const std::lock_guard<std::mutex> lock(m_driveLock);
        auto pDrives = std::make_shared<std::vector<SDriveState>>();
        for (const SDriveInfo& drive : pPlatform->EnumerateDrives()) {
            SDriveState state;
            state.report = pScanner->Inspect(drive);
            pDrives->push_back(std::move(state));
        }

        return [this, pDrives] {
            for (SDriveState& state : *pDrives) { // keep the IDs that were already read
                for (SDriveState& old : m_drives) {
                    if (old.report.drive.path == state.report.drive.path && old.report.drive.serial == state.report.drive.serial) {
                        state.flash = std::move(old.flash);
                    }
                }
            }

            m_drives = std::move(*pDrives);
            if (m_selected >= m_drives.size()) {
                m_selected = 0;
            }
        };
    };
    m_worker.Start(job, WakeUp());
}

void CApp::ReadFlash() {
    const auto job = [this, index = m_selected, report = m_drives[m_selected].report, family = m_family]() -> CWorker::Completion {
        const std::lock_guard<std::mutex> lock(m_driveLock);
        auto pFlash = std::make_shared<SFlashReport>(pScanner->ReadFlash(report, family));
        return [this, index, pFlash] {
            m_drives[index].flash = std::move(*pFlash);
            m_reading = false;
        };
    };

    m_reading = true;
    m_page = 0;
    m_status.clear();
    m_worker.Start(job, WakeUp());
}

void CApp::RefreshHealth() {
    if (m_worker.IsBusy() || m_healthWorker.IsBusy() || m_drives.empty()) {
        return;
    }

    const auto job = [this, drive = m_drives[m_selected].report.drive]() -> CWorker::Completion {
        const std::lock_guard<std::mutex> lock(m_driveLock);
        auto pData = std::make_shared<SHealthData>(pScanner->ReadHealth(drive));
        return [this, path = drive.path, pData] {
            ApplyHealth(path, std::move(*pData));
        };
    };
    m_healthWorker.Start(job, WakeUp());
}

void CApp::ApplyHealth(const std::string& path, SHealthData data) {
    for (SDriveState& state : m_drives) {
        if (state.report.drive.path != path) {
            continue;
        }
        if (data.health) {
            state.report.health = std::move(data.health);
        }
        if (data.smart) {
            state.report.smart = std::move(data.smart);
        }
    }
}

void CApp::SelectDrive(size_t index) {
    if (index != m_selected) {
        m_selected = index;
        m_family = EFamily::Unknown; // a forced controller type belongs to one drive only
        m_status.clear();
    }
}

void CApp::SaveReport() {
    wchar_t path[MAX_PATH] = L"ssd-flash-id";
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = m_pWindow->Handle();
    dialog.lpstrFilter = L"Text (*.txt)\0*.txt\0JSON (*.json)\0*.json\0";
    dialog.lpstrDefExt = L"txt";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) {
        return;
    }

    const SDriveState& state = m_drives[m_selected];
    const SFlashReport* pFlash = state.flash ? &*state.flash : nullptr;
    const std::string text = dialog.nFilterIndex == 2 ? pReport->Json(state.report, pFlash) : pReport->Text(state.report, pFlash);
    std::ofstream file(std::filesystem::path(path), std::ios::binary);
    file << text;
    file.close();
    m_status = (file ? Tr("Saved: ", "Сохранено: ") : Tr("Could not save: ", "Не удалось сохранить: ")) + CWinText::ToUtf8(path);
}

void CApp::RestartElevated() {
    const CResult r = pPlatform->RestartElevated(pLang->Get() == ELang::English ? "--lang=en" : "");
    if (r) {
        m_pWindow->Close();
        return;
    }
    m_status = r.Error();
}

void CApp::Draw() {
    m_worker.Poll();
    m_healthWorker.Poll();

    const ImGuiViewport* pViewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(pViewport->Pos);
    ImGui::SetNextWindowSize(pViewport->Size);
    ImGui::Begin("main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pTheme->Px(16.0f), pTheme->Px(20.0f)));
    ImGui::BeginChild("sidebar", ImVec2(pTheme->Px(kSidebarWidth), 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    DrawSidebar();
    ImGui::EndChild();

    const float line = pViewport->Pos.x + pTheme->Px(kSidebarWidth);
    ImGui::GetWindowDrawList()->AddLine(ImVec2(line, pViewport->Pos.y + 1.0f), ImVec2(line, pViewport->Pos.y + pViewport->Size.y - 1.0f), ImGui::GetColorU32(CTheme::kLine), pTheme->Px(1.0f));

    ImGui::SameLine(0.0f, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pTheme->Px(24.0f), pTheme->Px(20.0f)));
    ImGui::BeginChild("content", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    DrawContent();
    ImGui::EndChild();
    ImGui::End();
}

void CApp::DrawSidebar() {
    m_logo.Draw(pTheme->Px(193.0f), pTheme->Px(30.0f));
    CWidgets::Gap(20.0f);

    const float button = pTheme->Px(CWidgets::kButtonHeight);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, pTheme->Px(4.0f)));
    ImGui::BeginChild("drives", ImVec2(0.0f, -button - pTheme->Px(8.0f)));
    ImGui::BeginDisabled(m_worker.IsBusy());
    for (size_t i = 0; i < m_drives.size(); ++i) {
        DrawDrive(i);
    }

    ImGui::EndDisabled();
    ImGui::EndChild();
    ImGui::PopStyleVar();

    const bool scanning = m_worker.IsBusy() && !m_reading;
    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - pTheme->Px(20.0f) - button);
    ImGui::BeginDisabled(m_worker.IsBusy());
    if (CWidgets::IconButton(EIcon::Refresh, scanning ? Tr("Looking for drives...", "Ищу диски...") : Tr("Refresh the list", "Обновить список"), ImGui::GetContentRegionAvail().x, button)) {
        Rescan();
    }
    ImGui::EndDisabled();
}

void CApp::DrawDrive(size_t index) {
    const SDriveInfo& drive = m_drives[index].report.drive;
    const bool selected = index == m_selected;
    const ImVec2 padding(pTheme->Px(10.0f), pTheme->Px(8.0f));
    const float line = ImGui::GetTextLineHeight();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size(ImGui::GetContentRegionAvail().x, line + pTheme->Px(CTheme::kSmallSize) + padding.y * 2.0f);

    ImGui::PushID(static_cast<int>(index));
    if (ImGui::InvisibleButton("##drive", size)) {
        SelectDrive(index);
    }

    ImGui::PopID();

    ImDrawList* pList = ImGui::GetWindowDrawList();
    if (selected || ImGui::IsItemHovered()) {
        pList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), ImGui::GetColorU32(CTheme::kRaised), pTheme->Px(CTheme::kRounding));
    }

    const float width = size.x - padding.x * 2.0f;
    const std::string title = CWidgets::Shorten(drive.model.empty() ? drive.ShortName() : drive.model, width);
    pList->AddText(ImVec2(origin.x + padding.x, origin.y + padding.y), ImGui::GetColorU32(selected ? CTheme::kAccent : CTheme::kText), title.c_str());

    ImGui::PushFont(nullptr, CTheme::kSmallSize);
    const std::string mounts = drive.mounts.empty() ? "" : drive.MountList() + " ";
    const std::string details = CWidgets::Shorten(mounts + CText::Size(drive.size) + ", " + drive.BusName(), width);
    pList->AddText(ImVec2(origin.x + padding.x, origin.y + padding.y + line), ImGui::GetColorU32(CTheme::kMuted), details.c_str());
    ImGui::PopFont();
}

void CApp::DrawContent() {
    const SDriveState* pState = m_drives.empty() ? nullptr : &m_drives[m_selected];
    DrawHeader(pState);
    if (!pState) {
        return;
    }

    CWidgets::Gap(18.0f);
    DrawStats(pState->report);
    CWidgets::Gap(18.0f);
    DrawToolbar(*pState);
    CWidgets::Gap(14.0f);
    DrawTabs();
    CWidgets::Gap(16.0f);

    const float status = m_status.empty() ? 0.0f : ImGui::GetTextLineHeightWithSpacing();
    ImGui::PushID(static_cast<int>(m_selected * m_pages.size() + m_page)); // every page has its own scroll position
    ImGui::BeginChild("page", ImVec2(0.0f, -status));
    m_pages[m_page]->Draw(*pState);
    ImGui::EndChild();
    ImGui::PopID();
    if (!m_status.empty()) {
        CWidgets::Text(CWidgets::Shorten(m_status, ImGui::GetContentRegionAvail().x), CTheme::kMuted);
    }
}

void CApp::DrawHeader(const SDriveState* pState) {
    const ImVec2 start = ImGui::GetCursorPos();
    const float right = start.x + ImGui::GetContentRegionAvail().x;
    const float close = pTheme->Px(kTopButton);

    ImGui::SetCursorPos(ImVec2(right - close, start.y));
    if (CWidgets::IconButton(EIcon::Close, Tr("Close the program", "Закрыть программу"), kTopButton)) {
        m_pWindow->Close();
    }

    ImGui::SetCursorPos(ImVec2(right - close - pTheme->Px(8.0f), start.y));
    DrawLanguage();

    ImGui::SetCursorPos(start);
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    if (pState) {
        const SDriveInfo& drive = pState->report.drive;
        ImGui::PushFont(pTheme->Bold(), 32.0f);
        CWidgets::Text(CWidgets::Shorten(drive.model.empty() ? drive.ShortName() : drive.model, ImGui::GetContentRegionAvail().x - pTheme->Px(200.0f)));
        ImGui::PopFont();
        CWidgets::Text(Subtitle(*pState), CTheme::kMuted);
    }
    else {
        CWidgets::Title(m_worker.IsBusy() ? Tr("Looking for drives...", "Ищу диски...") : Tr("No drives found", "Диски не найдены"), 32.0f);
    }

    ImGui::PopStyleVar();
    ImGui::EndGroup();

    const bool menuOpen = m_languages.IsOpen() || m_controllers.IsOpen(); // a click outside must reach the open list
    m_pWindow->SetDragArea(menuOpen ? 0.0f : pTheme->Px(56.0f), pTheme->Px(210.0f));
}

void CApp::DrawLanguage() {
    std::vector<SDropdownItem> items;
    for (const ELang lang : {ELang::Russian, ELang::English}) {
        SDropdownItem item;
        item.text = lang == ELang::Russian ? "Русский" : "English";
        item.iconWidth = CFlag::kWidth;
        item.icon = [lang](ImVec2 position, float height) {
            CFlag::Draw(lang, position, height);
        };
        items.push_back(std::move(item));
    }

    size_t selected = pLang->Get() == ELang::Russian ? 0 : 1;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() - CDropdown::Width(items[selected]));
    ImGui::BeginDisabled(m_worker.IsBusy());
    if (m_languages.Draw(items, selected, kTopButton, 140.0f)) {
        pLang->Set(selected == 0 ? ELang::Russian : ELang::English);
        m_status.clear();
        Rescan(); // some texts are stored in the reports
    }
    ImGui::EndDisabled();
}

std::string CApp::Subtitle(const SDriveState& state) {
    const SDriveReport& report = state.report;
    std::string text = report.detection.controller;
    if (state.flash && state.flash->result && !state.flash->controller.empty()) {
        text = state.flash->controller;
    }

    if (text.empty()) {
        const CController* pController = pControllers->Find(report.detection.family);
        text = pController ? pController->Title() : Tr("Unknown controller", "Контроллер не распознан");
    }

    if (!report.drive.firmware.empty()) {
        text += Tr(", firmware ", ", прошивка ") + report.drive.firmware;
    }

    if (report.drive.pcie && report.drive.pcie->currentGen != 0) {
        text += CText::Format(", PCIe Gen%d x%d", report.drive.pcie->currentGen, report.drive.pcie->currentWidth);
    }
    return text;
}

void CApp::DrawStats(const SDriveReport& report) {
    std::string temperature, wear, written, hours;
    if (report.health) {
        temperature = CText::Format("%d °C", report.health->Temperature());
        wear = CText::Format("%d %%", report.health->UsedPercent());
        written = CText::Size(report.health->BytesWritten());
        hours = CText::Number(report.health->PowerOnHours());
    }
    else if (report.smart) { // wear and written data have no common SATA attribute
        if (const std::optional<uint64_t> raw = report.smart->Raw(194)) {
            temperature = CText::Format("%u °C", static_cast<unsigned>(*raw & 0xFF));
        }
        if (const std::optional<uint64_t> raw = report.smart->Raw(9)) {
            hours = CText::Number(*raw & 0xFFFFFFFF);
        }
    }

    const float left = ImGui::GetCursorPosX();
    const float column = ImGui::GetContentRegionAvail().x / 4.0f;
    CWidgets::Stat(Tr("Temperature", "Температура"), temperature);
    ImGui::SameLine(left + column);
    CWidgets::Stat(Tr("Wear", "Износ"), wear);
    ImGui::SameLine(left + column * 2.0f);
    CWidgets::Stat(Tr("Written", "Записано"), written);
    ImGui::SameLine(left + column * 3.0f);
    CWidgets::Stat(Tr("Power-on hours", "Часов работы"), hours);
}

void CApp::DrawToolbar(const SDriveState& state) {
    ImGui::BeginDisabled(m_worker.IsBusy());
    if (!m_elevated) {
        if (CWidgets::PrimaryButton(Tr("Run as administrator", "Запустить от администратора"))) {
            m_pWindow->Post([this] {
                RestartElevated();
            });
        }
    }
    else if (CWidgets::PrimaryButton(m_reading ? Tr("Reading...", "Читаю...") : Tr("Read Flash ID", "Прочитать Flash ID"))) {
        ReadFlash();
    }

    ImGui::SameLine();
    DrawControllers(state.report);

    const char* pSave = Tr("Save report", "Сохранить отчет");
    ImGui::SameLine(ImGui::GetWindowWidth() - pTheme->Px(24.0f) - ImGui::CalcTextSize(pSave).x);
    if (CWidgets::TextButton(pSave, CTheme::kAccent)) {
        m_pWindow->Post([this] {
            SaveReport();
        });
    }
    ImGui::EndDisabled();
}

void CApp::DrawControllers(const SDriveReport& report) {
    std::vector<SDropdownItem> items(1);
    std::vector<EFamily> families(1, EFamily::Unknown);
    items[0].text = Tr("Controller: auto", "Контроллер: авто");
    const auto add = [&items, &families](const CController& controller) {
        SDropdownItem item;
        item.text = controller.Title();
        items.push_back(std::move(item));
        families.push_back(controller.Family());
    };

    if (report.drive.bus == EBus::Nvme) {
        for (const auto& pController : pControllers->Nvme()) {
            add(*pController);
        }
    }
    else {
        for (const auto& pController : pControllers->Sata()) {
            add(*pController);
        }
    }

    size_t selected = 0;
    for (size_t i = 0; i < families.size(); ++i) {
        if (families[i] == m_family) {
            selected = i;
        }
    }

    if (m_controllers.Draw(items, selected, CWidgets::kButtonHeight, 190.0f)) {
        m_family = families[selected];
    }
}

void CApp::DrawTabs() {
    for (size_t i = 0; i < m_pages.size(); ++i) {
        if (i != 0) {
            ImGui::SameLine(0.0f, pTheme->Px(24.0f));
        }
        ImGui::PushID(static_cast<int>(i));
        if (CWidgets::TextButton(m_pages[i]->Title(), i == m_page ? CTheme::kAccent : CTheme::kMuted)) {
            m_page = i;
        }
        ImGui::PopID();
    }

    const ImVec2 from(ImGui::GetCursorScreenPos().x, ImGui::GetItemRectMax().y);
    ImGui::GetWindowDrawList()->AddLine(from, ImVec2(from.x + ImGui::GetContentRegionAvail().x, from.y), ImGui::GetColorU32(CTheme::kLine), pTheme->Px(1.0f));
}
