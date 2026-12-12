#include "controller/nvme/Realtek.h"

CResult CRealtek::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const {
    struct SAttempt {
        SNvmeCommand read;
        const char* method;
    };

    std::vector<SAttempt> attempts; // V1 goes first on any hardware: V2 commands can hang some V2 controllers
    attempts.push_back({Command(0xFA, 0x80, 0, 0x00410000), "NVMe FAh (V1)"});
    if (options.realtek == ERealtekVariant::V2) {
        attempts.push_back({Command(0xFA, 0x80, 0xAFF03860, 0x00010001), "NVMe FAh (V2)"});
    }

    CResult last = CResult::Ok();
    for (const SAttempt& attempt : attempts) {
        last = pDevice->NoData(Command(0xFC, 0, 0, 0x0050FFFF)); // a vendor read can drop the unlock
        if (!last) {
            continue;
        }

        CBuffer buffer(512);
        last = pDevice->Read(attempt.read, buffer);
        if (!last) {
            continue;
        }

        ScanBanks(result, buffer, 0, buffer.Size());
        if (!result.banks.empty()) {
            result.method = attempt.method;
            return CResult::Ok();
        }
    }
    return last ? NoBanks() : last;
}
