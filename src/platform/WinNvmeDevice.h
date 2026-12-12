#pragma once

#include "device/NvmeDevice.h"
#include "platform/WinHandle.h"

class CWinNvmeDevice : public CNvmeDevice {
public:
    CWinNvmeDevice(CWinHandle handle, bool canSendCommands) : m_handle(std::move(handle)), m_canSendCommands(canSendCommands) { }

protected:
    CResult DoAdmin(EDirection direction, const SNvmeCommand& command, uint8_t* pData, size_t size) override;
    CResult DoIdentify(uint8_t cns, uint32_t nsid, CBuffer& buffer) override;
    CResult DoLogPage(uint8_t page, CBuffer& buffer) override;

private:
    CResult Query(DWORD property, DWORD dataType, DWORD value, DWORD subValue, uint8_t* pData, size_t size);
    static std::string DriverStatus(DWORD errorCode);

    CWinHandle m_handle;
    bool m_canSendCommands; // the handle was opened by an administrator
};
