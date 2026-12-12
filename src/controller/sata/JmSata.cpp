#include "controller/sata/JmSata.h"

#include "common/Lang.h"
#include "common/Text.h"

const CJmSata::SChip* CJmSata::FindChip(const CBuffer& firmware) {
    static const SChip chips[] = {
        {",MA1102", "MAS1102", 0x474, 3, 0x894, 80},
        {",DM1102", "MAS1102", 0x474, 3, 0x894, 80},
        {",MK8215", "MAS0902", 0x450, 4, 0x568, 32},
        {",DM9343", "MAS0902", 0x450, 4, 0x568, 32},
        {",805", "MK8115", 0, 0, 0x4A8, 16},
        {",670", "JMF670", 0, 0, 0x4A8, 16},
        {",667", "JMF667", 0, 0, 0x4A8, 16},
        {",662", "JMF662", 0, 0, 0x4A8, 16},
        {",661", "JMF661", 0, 0, 0x4A8, 16},
        {",61X", "JMF612", 0, 0, 0x4A8, 16},
        {",608", "JMF608", 0, 0, 0x4A8, 16},
        {",607", "JMF607", 0, 0, 0x4A8, 16},
        {",606", "JMF606", 0, 0, 0x4A8, 16},
        {",605", "JMF605", 0, 0, 0x4A8, 16}
    };

    for (const SChip& chip : chips) {
        if (firmware.Find(chip.signature) >= 0) {
            return &chip;
        }
    }
    return nullptr;
}

std::string CJmSata::NandName(const CBuffer& firmware, const SChip& chip) {
    size_t length = 0;
    while (length < chip.nandNameSize) {
        const uint8_t byte = firmware[chip.nandName + length];
        if (byte < 0x20 || byte > 0x7A) {
            break;
        }
        ++length;
    }
    return firmware.Ascii(chip.nandName, length);
}

CResult CJmSata::Exchange(CAtaDevice* pDevice, const CBuffer& request, uint8_t writeCount, uint8_t readCount, CBuffer& reply) {
    if (CResult r = pDevice->PioOut(Taskfile(0x88, 0x12, writeCount, 0xFF, 0, 0, 0xE0), request); !r) {
        return r;
    }
    return pDevice->PioIn(Taskfile(0x86, request[2], readCount, 0x12, 0, 0, 0xE0), reply);
}

CResult CJmSata::ReadFirmware(CAtaDevice* pDevice, CBuffer& firmware) const {
    pDevice->NoData(Taskfile(0xEF, 0xDA, 0x41, 0, 0, 0, 0xE0)); // a controller accepts one unlock and aborts the other
    pDevice->NoData(Taskfile(0xEF, 0xDC, 0x4A, 0, 0, 0, 0xE0));

    const CBuffer requests[] = {
        CBuffer::Request({0xFF, 0xE5, 0x86, 0x03}, 512),
        CBuffer::Request({0xFF, 0xE5, 0x04, 0xFF}, 512)
    };

    CResult last = CResult::Ok();
    for (const CBuffer& request : requests) {
        firmware.Clear();
        last = Exchange(pDevice, request, 1, 8, firmware);
        if (last && !firmware.IsBlank()) {
            return CResult::Ok();
        }
    }
    return last ? NoBanks() : last;
}

CResult CJmSata::ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const {
    CBuffer firmware(4096);
    if (CResult r = ReadFirmware(pDevice, firmware); !r) {
        return r;
    }

    const SChip* pChip = FindChip(firmware);
    if (!pChip) {
        return CResult::Fail(Tr("the response does not name a known JMicron/Maxio controller", "в ответе нет имени известного контроллера JMicron/Maxio"));
    }

    const std::string nand = NandName(firmware, *pChip);
    result.controller = nand.empty() ? pChip->name : CText::Format("%s (%s)", pChip->name, nand.c_str());
    if (pChip->bankTable == 0) {
        return CResult::Fail(CText::Format(Tr("found %s, but flash IDs can only be read on MAS1102 and MAS0902", "найден %s, но чтение Flash ID поддерживают только MAS1102 и MAS0902"), result.controller.c_str()));
    }

    size_t number = 0;
    for (size_t i = 0; i < 32; ++i) {
        const uint8_t entry = firmware[pChip->bankTable + i];
        if (entry == 0xFF) {
            continue;
        }
        CBuffer request = CBuffer::Request({0xFF, 0xE5, 0x36}, 512);
        request[0x07] = static_cast<uint8_t>(entry >> pChip->ceShift);
        request[0x1C] = entry;
        CBuffer reply(512);
        if (Exchange(pDevice, request, 0x34, 0x34, reply)) {
            AddBank(result, number, reply.Data(), 7);
        }
        ++number;
    }

    if (result.banks.empty()) {
        return NoBanks();
    }

    result.method = "ATA 88h/86h";
    return CResult::Ok();
}
