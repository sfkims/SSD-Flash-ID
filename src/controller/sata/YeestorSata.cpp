#include "controller/sata/YeestorSata.h"

#include "common/Text.h"

CResult CYeestorSata::ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const {
    CResult last = CResult::Ok();
    for (const unsigned lba : {0x5500u, 0x0055u, 0xAA00u, 0x00AAu, 0x55AAu}) {
        CBuffer buffer(512);
        last = pDevice->DmaIn(Taskfile(0xC8, 0x00, 1, static_cast<uint8_t>(lba), static_cast<uint8_t>(lba >> 8), 0x00, 0x40), buffer);
        if (!last) {
            continue;
        }
        ScanLeadingBanks(result, buffer, 16);
        if (!result.banks.empty()) {
            result.method = CText::Format("ATA C8h (LBA %04Xh)", lba);
            return CResult::Ok();
        }
    }
    return last ? NoBanks() : last;
}
