#pragma once

#include "controller/Controller.h"

class CMaxio : public CNvmeController {
public:
    CMaxio() : CNvmeController(EFamily::Maxio, "Maxio") { }

    bool IsReadOnly() const override { // every read is preceded by a request write
        return false;
    }

    std::vector<uint8_t> Opcodes() const override {
        return {0xC1, 0xC2};
    }

    bool Probe(CNvmeDevice* pDevice) const override;
    CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const override;

private:
    static CResult Request(CNvmeDevice* pDevice, uint8_t subcommand, uint8_t channel, uint8_t ce);
};
