#include "controller/sata/SmiSata.h"

CResult CSmiSata::ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const {
    struct SMagic {
        uint8_t lbaMid;
        const char* method;
    };

    static const SMagic magics[] = {
        {0x00, "ATA 20h (LBA 00AAh)"},
        {0x55, "ATA 20h (LBA 55AAh)"}
    };

    CBuffer buffer(512);
    if (pDevice->PioIn(Taskfile(0xB0, 0x00, 1, 0x00, 0x4F, 0xC2, 0x40), buffer) && AddBank(result, 0, buffer.Data())) {
        result.method = "ATA B0h (SMART FID)";
        return CResult::Ok();
    }

    CResult last = CResult::Ok();
    for (const SMagic& magic : magics) { // other controllers return an ordinary sector here
        buffer.Clear();
        last = pDevice->PioIn(Taskfile(0x20, 0x00, 1, 0xAA, magic.lbaMid, 0x00, 0xE0), buffer);
        if (!last) {
            continue;
        }
        ScanLeadingBanks(result, buffer, 16);
        if (!result.banks.empty()) {
            result.method = magic.method;
            return CResult::Ok();
        }
    }
    return last ? NoBanks() : last;
}
