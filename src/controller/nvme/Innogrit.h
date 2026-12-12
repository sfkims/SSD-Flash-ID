#pragma once

#include "controller/Controller.h"

class CInnogrit : public CNvmeController {
public:
    CInnogrit() : CNvmeController(EFamily::Innogrit, "Innogrit") { }

    bool IsReadOnly() const override {
        return true;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xF2};
    }

    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;
};
