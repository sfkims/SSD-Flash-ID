#pragma once

#include "controller/Controller.h"

class CRealtek : public CNvmeController {
public:
    CRealtek() : CNvmeController(EFamily::Realtek, "Realtek") { }

    bool IsReadOnly() const override { // needs an unlock command
        return false;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xFC, 0xFA};
    }

    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;
};
