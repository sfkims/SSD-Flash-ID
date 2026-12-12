#include "controller/nvme/Smi.h"

CResult CSmi::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    constexpr size_t kBanks = 0x30, kName = 0x1F0;

    CBuffer buffer(2048);
    if (CResult r = pDevice->Read(Command(0xC2, 0x200, 0x40, 0x01), buffer); !r) {
        return r;
    }

    ScanBanks(result, buffer, kBanks, kName);
    if (result.banks.empty()) {
        return NoBanks();
    }

    size_t length = 0;
    while (kName + length < buffer.Size() && buffer[kName + length] != 0) {
        ++length;
    }

    result.controller = buffer.Ascii(kName, length);
    result.method = "NVMe C2h/40h";
    return CResult::Ok();
}
