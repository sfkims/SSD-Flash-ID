#include "controller/sata/SandForceSata.h"

CResult CSandForceSata::ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const {
    const CBuffer request = CBuffer::Request({0x01, 0x34, 0xC0}, 512);
    if (CResult r = pDevice->PioOut(Taskfile(0xB0, 0xD6, 1, 0xE0, 0x4F, 0xC2, 0x00), request); !r) { // SMART WRITE LOG E0h
        return r;
    }

    CBuffer buffer(512);
    if (CResult r = pDevice->PioIn(Taskfile(0xB0, 0xD5, 1, 0xE1, 0x4F, 0xC2, 0x00), buffer); !r) { // SMART READ LOG E1h
        return r;
    }

    ScanLeadingBanks(result, buffer, 16);
    if (result.banks.empty()) {
        return NoBanks();
    }

    result.method = "ATA SMART log E0h/E1h";
    return CResult::Ok();
}
