#include "platform/WinHandle.h"

#include <utility>

CWinHandle::CWinHandle(const wchar_t* pPath, DWORD access) {
    m_handle = CreateFileW(pPath, access, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
}

CWinHandle::~CWinHandle() {
    Close();
}

CWinHandle::CWinHandle(CWinHandle&& other) noexcept : m_handle(std::exchange(other.m_handle, INVALID_HANDLE_VALUE)) {
}

CWinHandle& CWinHandle::operator=(CWinHandle&& other) noexcept {
    if (this != &other) {
        Close();
        m_handle = std::exchange(other.m_handle, INVALID_HANDLE_VALUE);
    }
    return *this;
}

bool CWinHandle::Ioctl(DWORD code, void* pIn, DWORD inSize, void* pOut, DWORD outSize) const {
    DWORD returned = 0;
    return DeviceIoControl(m_handle, code, pIn, inSize, pOut, outSize, &returned, nullptr) != FALSE;
}

void CWinHandle::Close() {
    if (IsValid()) {
        CloseHandle(m_handle);
        m_handle = INVALID_HANDLE_VALUE;
    }
}
