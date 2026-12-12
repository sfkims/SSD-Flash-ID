#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

class CWinHandle {
public:
    CWinHandle() = default;
    CWinHandle(const wchar_t* pPath, DWORD access);
    ~CWinHandle();

    CWinHandle(CWinHandle&& other) noexcept;
    CWinHandle& operator=(CWinHandle&& other) noexcept;

    bool IsValid() const {
        return m_handle != INVALID_HANDLE_VALUE;
    }

    bool Ioctl(DWORD code, void* pIn, DWORD inSize, void* pOut, DWORD outSize) const;

private:
    void Close();

    HANDLE m_handle = INVALID_HANDLE_VALUE;
};
