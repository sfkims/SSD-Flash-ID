#include "controller/nvme/Tenafe.h"

CResult CTenafe::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    CBuffer config(4096);
    config[0x00] = 0x03;
    config[0x02] = 0x0C;
    config[0x04] = 0x01;
    config[0x08] = 0x08;
    config[0x0D] = 0x04;
    config[0x11] = 0x04;

    SNvmeCommand request = Command(0xC1, 0x400, 0x08);
    request.nsid = 1;
    if (CResult r = pDevice->Write(request, config); !r) {
        return r;
    }

    SNvmeCommand read = Command(0xC2, 0x400, 0x08);
    read.nsid = 1;
    CBuffer buffer(4096);
    if (CResult r = pDevice->Read(read, buffer); !r) {
        return r;
    }

    ScanBanks(result, buffer, 0x50, 0x50 + 32 * 8);
    if (result.banks.empty()) {
        return NoBanks();
    }

    result.method = "NVMe C1h/C2h 08h";
    return CResult::Ok();
}
