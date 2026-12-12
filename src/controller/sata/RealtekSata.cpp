#include "controller/sata/RealtekSata.h"

CResult CRealtekSata::ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const {
    SAtaTaskfile setup = Taskfile(0xFC, 0x50, 0xFF, 0, 0, 0, 0xE0);
    setup.ext = true;
    setup.prevCount = 0xFF;
    if (CResult r = pDevice->NoData(setup); !r) {
        return r;
    }

    SAtaTaskfile primary = Taskfile(0xFA, 0x01, 1, 0x20, 0x04, 0xF0, 0xE0);
    primary.ext = true;
    primary.prevLbaLow = 0xAF;
    SAtaTaskfile extended = Taskfile(0xFA, 0x41, 1, 0, 0, 0, 0xE0);
    extended.ext = true;

    CResult last = CResult::Ok();
    for (const SAtaTaskfile& taskfile : {primary, extended}) {
        CBuffer buffer(512);
        last = pDevice->PioIn(taskfile, buffer);
        if (!last) {
            continue;
        }

        ScanLeadingBanks(result, buffer, 8);
        if (!result.banks.empty()) {
            result.method = taskfile.features == 0x01 ? "ATA FAh/01h" : "ATA FAh/41h";
            return CResult::Ok();
        }
    }
    return last ? NoBanks() : last;
}
