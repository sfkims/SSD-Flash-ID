#pragma once

#include "controller/Controller.h"

class CSmi : public CNvmeController {
public:
    CSmi() : CNvmeController(EFamily::Smi, "Silicon Motion") { }

    bool IsReadOnly() const override {
        return true;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xC2};
    }

    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;
};
