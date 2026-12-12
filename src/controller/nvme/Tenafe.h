#pragma once

#include "controller/Controller.h"

class CTenafe : public CNvmeController {
public:
    CTenafe() : CNvmeController(EFamily::Tenafe, "Tenafe") { }

    bool IsReadOnly() const override {
        return false;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xC1, 0xC2};
    }

    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;
};
