#pragma once

#include <string>

class CWinText {
public:
    static std::wstring ToWide(const std::string& s);
    static std::string ToUtf8(const std::wstring& s);

    static std::string Error(unsigned long code); // "Access is denied (5)"
    static std::string LastError();
};
