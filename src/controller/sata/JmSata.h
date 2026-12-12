#pragma once

#include "controller/Controller.h"

class CJmSata : public CSataController {
public:
    CJmSata() : CSataController(EFamily::JmSata, "JMicron/Maxio") { }

    bool IsReadOnly() const override {
        return false;
    }

    CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const override;

private:
    struct SChip {
        const char* signature;
        const char* name;
        size_t bankTable; // 0 = flash IDs cannot be read
        unsigned ceShift;
        size_t nandName, nandNameSize; // NAND part stored as text
    };

    static const SChip* FindChip(const CBuffer& firmware);
    static std::string NandName(const CBuffer& firmware, const SChip& chip);

    CResult ReadFirmware(CAtaDevice* pDevice, CBuffer& firmware) const;
    static CResult Exchange(CAtaDevice* pDevice, const CBuffer& request, uint8_t writeCount, uint8_t readCount, CBuffer& reply);
};
