#include "platform/WinText.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "platform/WinHandle.h"

std::wstring CWinText::ToWide(const std::string& s) {
    const int size = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(size), L'\0');
    if (size > 0) {
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], size);
    }
    return out;
}

std::string CWinText::ToUtf8(const std::wstring& s) {
    const int size = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(size), '\0');
    if (size > 0) {
        WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], size, nullptr, nullptr);
    }
    return out;
}

std::string CWinText::Error(unsigned long code) {
    constexpr DWORD kFlags = FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
    const bool russian = pLang->Get() == ELang::Russian;
    const DWORD language = russian ? MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT) : MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);

    wchar_t text[512] = {};
    DWORD length = FormatMessageW(kFlags, nullptr, code, language, text, 512, nullptr);
    if (length == 0) { // this language is not installed
        length = FormatMessageW(kFlags, nullptr, code, 0, text, 512, nullptr);
    }

    std::string message = CText::Trim(ToUtf8(std::wstring(text, length)));
    if (!message.empty() && message.back() == '.') {
        message.pop_back();
    }
    return CText::Format("%s (%lu)", message.empty() ? "Windows error" : message.c_str(), code);
}

std::string CWinText::LastError() {
    return Error(GetLastError());
}
