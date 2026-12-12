#pragma once

#include "platform/DriveInfo.h"
#include "platform/WinHandle.h"

#include <map>

class CDriveEnumerator {
public:
    std::vector<SDriveInfo> Enumerate() const;

private:
    using LetterMap = std::map<DWORD, std::vector<std::string>>; // disk number -> "C:"

    static LetterMap DriveLetters();
    static void ReadDescriptor(const CWinHandle& handle, SDriveInfo& drive);
    static std::optional<SPcieInfo> ReadPcie(DWORD diskNode);
    static int PciProperty(DWORD node, DWORD propertyId);
    static unsigned HexAfter(const std::wstring& text, const wchar_t* pTag, size_t digits);
};
