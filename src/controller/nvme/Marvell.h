#pragma once

#include "controller/Controller.h"

class CMarvell : public CNvmeController {
public:
    CMarvell() : CNvmeController(EFamily::Marvell, "Marvell") { }

    bool IsReadOnly() const override {
        return false;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xFE, 0xFD};
    }

    bool Probe(CNvmeDevice* pDevice) const override;
    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;

private:
    static CResult ReadFirmwareInfo(CNvmeDevice* pDevice, CBuffer& info);
};
