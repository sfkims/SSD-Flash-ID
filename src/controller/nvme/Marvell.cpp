#include "controller/nvme/Marvell.h"

#include "common/Lang.h"

CResult CMarvell::ReadFirmwareInfo(CNvmeDevice* pDevice, CBuffer& info) {
    if (CResult r = pDevice->Read(Command(0xFE, 0x80, 0, 0, 0, 0xA1), info); !r) {
        return r;
    }

    if (info.Find("DM1160") != 0 && info.Find("DM1140") != 0) {
        return CResult::Fail(Tr("this is not a Marvell 88NV1160/1140 controller", "это не контроллер Marvell 88NV1160/1140"));
    }
    return CResult::Ok();
}

bool CMarvell::Probe(CNvmeDevice* pDevice) const {
    CBuffer info(512);
    return ReadFirmwareInfo(pDevice, info).IsOk();
}

CResult CMarvell::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    CBuffer info(512);
    if (CResult r = ReadFirmwareInfo(pDevice, info); !r) {
        return r;
    }

    result.controller = info.Token(0, 64);

    if (CResult r = pDevice->Write(Command(0xFD, 0x80, 0, 0, 0x6299, 0x50), CBuffer::Request({0x01}, 512)); !r) {
        return r;
    }

    CBuffer buffer(1024);
    if (CResult r = pDevice->Read(Command(0xFE, 0x100, 0, 0, 0x6299, 0x50), buffer); !r) {
        return r;
    }

    ScanBanks(result, buffer, 0, 64 * 8);
    if (result.banks.empty()) {
        return NoBanks();
    }

    result.method = "NVMe FDh/FEh";
    return CResult::Ok();
}
