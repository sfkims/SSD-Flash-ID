#include "platform/Platform.h"

#include "platform/DriveEnumerator.h"
#include "platform/WinAtaDevice.h"
#include "platform/WinNvmeDevice.h"
#include "platform/WinText.h"

#include <shellapi.h>

std::vector<SDriveInfo> CPlatform::EnumerateDrives() const {
    return CDriveEnumerator().Enumerate();
}

std::unique_ptr<CNvmeDevice> CPlatform::OpenNvme(const std::string& path, CResult& result) const {
    const std::wstring wide = CWinText::ToWide(path);
    CWinHandle handle(wide.c_str(), GENERIC_READ | GENERIC_WRITE);
    const bool canSendCommands = handle.IsValid();
    if (!canSendCommands) {
        handle = CWinHandle(wide.c_str(), 0); // enough for Identify and SMART
    }

    if (!handle.IsValid()) {
        result = CResult::Fail(path + ": " + CWinText::LastError());
        return nullptr;
    }

    result = CResult::Ok();
    return std::make_unique<CWinNvmeDevice>(std::move(handle), canSendCommands);
}

std::unique_ptr<CAtaDevice> CPlatform::OpenAta(const std::string& path, EBus bus, CResult& result) const {
    CWinHandle handle(CWinText::ToWide(path).c_str(), GENERIC_READ | GENERIC_WRITE);
    if (!handle.IsValid()) {
        result = CResult::Fail(path + ": " + CWinText::LastError());
        return nullptr;
    }

    result = CResult::Ok();
    if (bus == EBus::Usb) {
        return std::make_unique<CWinSatDevice>(std::move(handle));
    }
    return std::make_unique<CWinAtaDevice>(std::move(handle));
}

bool CPlatform::IsElevated() const {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        return false;
    }

    TOKEN_ELEVATION elevation = {};
    DWORD size = 0;
    const BOOL ok = GetTokenInformation(token, TokenElevation, &elevation, sizeof elevation, &size);
    CloseHandle(token);
    return ok && elevation.TokenIsElevated;
}

CResult CPlatform::RestartElevated(const std::string& arguments) const {
    const std::wstring parameters = CWinText::ToWide(arguments);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);

    SHELLEXECUTEINFOW info = {};
    info.cbSize = sizeof info;
    info.lpVerb = L"runas";
    info.lpFile = path;
    info.lpParameters = parameters.c_str();
    info.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&info)) {
        return CResult::Fail(CWinText::LastError());
    }
    return CResult::Ok();
}
