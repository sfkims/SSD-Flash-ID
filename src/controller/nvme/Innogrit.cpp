#include "controller/nvme/Innogrit.h"

#include "common/Text.h"

CResult CInnogrit::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    constexpr uint32_t kGrit = 0x54495247, kInno = 0x4F4E4E49; // "GRIT" "INNO"
    constexpr size_t kDeviceId = 0x62E, kEntrySize = 6;

    CBuffer buffer(4096);
    if (CResult r = pDevice->Read(Command(0xF2, 0x400, 0, 0, kGrit, kInno), buffer); !r) {
        return r;
    }

    const unsigned deviceId = buffer.U16(kDeviceId);
    const bool older = deviceId == 0x5208 || deviceId == 0x5216;
    const size_t begin = older ? 0x548 : 0x24E;
    const size_t count = older ? 32 : 64;
    ScanBanks(result, buffer, begin, begin + count * kEntrySize, kEntrySize);
    if (result.banks.empty()) {
        return NoBanks();
    }

    if (deviceId >= 0x5200 && deviceId <= 0x56FF) {
        result.controller = CText::Format("IG%04X", deviceId);
    }

    result.method = "NVMe F2h";
    return CResult::Ok();
}
