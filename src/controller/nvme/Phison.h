#pragma once

#include "controller/Controller.h"

class CPhison : public CNvmeController {
public:
    CPhison() : CNvmeController(EFamily::Phison, "Phison") { }

    bool IsReadOnly() const override {
        return true;
    }

    std::vector<uint8_t> Opcodes() const override {
        return { 0xD0, 0xD2 };
    }

    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;

    static uint32_t Crc(const SNvmeCommand& command); // signature for CDW15

private:
    static SNvmeCommand Signed(uint8_t opcode, uint32_t cdw10, uint32_t cdw12 = 0, uint32_t cdw13 = 0);
    static CResult Unlock(CNvmeDevice* pDevice); // enables the next vendor command
    static CResult ReadSystemInfo(CNvmeDevice* pDevice, CBuffer& info);
    static std::string ControllerName(const CBuffer& info);
    static void ReadBanks(CNvmeDevice* pDevice, SFlashResult& result);
    static void ScanSystemInfo(const CBuffer& info, SFlashResult& result);
};
