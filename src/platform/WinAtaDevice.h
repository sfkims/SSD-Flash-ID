#pragma once

#include "device/AtaDevice.h"
#include "platform/WinHandle.h"

class CWinAtaDevice : public CAtaDevice { // native SATA port
public:
    explicit CWinAtaDevice(CWinHandle handle) : m_handle(std::move(handle)) { }

protected:
    CResult DoExecute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) override;

private:
    CWinHandle m_handle;
};

class CWinSatDevice : public CAtaDevice { // USB bridge, ATA wrapped into SCSI
public:
    explicit CWinSatDevice(CWinHandle handle) : m_handle(std::move(handle)) { }

protected:
    CResult DoExecute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) override;

private:
    CWinHandle m_handle;
};
