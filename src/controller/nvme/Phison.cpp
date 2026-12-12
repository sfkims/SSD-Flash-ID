#include "controller/nvme/Phison.h"
#include "common/Lang.h"
#include <algorithm>

namespace {
    constexpr uint32_t kUnlockMagic = 0xFAEFFE6F; // D0h CDW13 that opens the next vendor command
}

CResult CPhison::ReadFlashId(CNvmeDevice* pDevice, const SReadOptions&, SFlashResult& result) const {
    CBuffer info(4096);
    if (CResult r = ReadSystemInfo(pDevice, info); !r) {
        return r;
    }

    result.controller = ControllerName(info);

    ReadBanks(pDevice, result); // the only way to learn the real number of banks
    if (!result.banks.empty()) {
        result.method = "NVMe D2h/90h";
        return CResult::Ok();
    }

    ScanSystemInfo(info, result); // E12 and newer also keep the IDs here
    if (!result.banks.empty()) {
        result.method = Tr("NVMe D2h/80h (unique IDs only)", "NVMe D2h/80h (только уникальные ID)");
        return CResult::Ok();
    }
    return NoBanks();
}

uint32_t CPhison::Crc(const SNvmeCommand& command) {
    CBuffer entry(64); // the submission queue entry
    const auto put = [&entry](size_t offset, uint32_t value) {
        for (size_t i = 0; i < 4; ++i) {
            entry[offset + i] = static_cast<uint8_t>(value >> (8 * i));
        }
    };

    entry[0] = command.opcode;
    put(0x28, command.cdw10);
    put(0x30, command.cdw12);
    put(0x34, command.cdw13);
    put(0x38, command.cdw14);
    entry[0x3C] = static_cast<uint8_t>(command.cdw15); // only the low 16 bits of CDW15 take part
    entry[0x3D] = static_cast<uint8_t>(command.cdw15 >> 8);

    uint16_t crc = 0; // CRC-16/XMODEM of the whole 64-byte entry
    for (size_t i = 0; i < 64; ++i) {
        crc = static_cast<uint16_t>(crc ^ (entry[i] << 8));
        for (int bit = 0; bit < 8; ++bit) {
            crc = static_cast<uint16_t>((crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1);
        }
    }

    const uint32_t swapped = uint32_t(crc >> 8) | (uint32_t(crc & 0xFF) << 8);
    return swapped << 16;
}

SNvmeCommand CPhison::Signed(uint8_t opcode, uint32_t cdw10, uint32_t cdw12, uint32_t cdw13) {
    SNvmeCommand command = Command(opcode, cdw10, cdw12, cdw13);
    command.cdw15 = Crc(command);
    return command;
}

CResult CPhison::Unlock(CNvmeDevice* pDevice) {
    return pDevice->NoData(Signed(0xD0, 0, 0, kUnlockMagic)); // the controller clears this after one command
}

CResult CPhison::ReadSystemInfo(CNvmeDevice* pDevice, CBuffer& info) {
    Unlock(pDevice);
    info.Clear();
    if (CResult r = pDevice->Read(Signed(0xD2, 0x400, 0x80), info); !r) {
        return r;
    }

    if (info.IsBlank()) {
        return CResult::Fail(Tr("the Phison controller returned an empty system-info response", "контроллер Phison вернул пустой ответ system info"));
    }
    return CResult::Ok();
}

std::string CPhison::ControllerName(const CBuffer& info) {
    for (const char* pPrefix : {"PS50", "PS31"}) {
        const ptrdiff_t offset = info.Find(pPrefix);
        if (offset >= 0) {
            return info.Token(static_cast<size_t>(offset), 16);
        }
    }
    return {};
}

void CPhison::ReadBanks(CNvmeDevice* pDevice, SFlashResult& result) {
    for (uint32_t bank = 0; bank < 8; ++bank) {
        Unlock(pDevice);
        CBuffer buffer(512);
        if (!pDevice->Read(Signed(0xD2, 0x80, (bank << 8) | 0x90), buffer)) {
            break;
        }
        AddBank(result, bank, buffer.Data());
    }
}

void CPhison::ScanSystemInfo(const CBuffer& info, SFlashResult& result) {
    for (size_t offset = 0; offset + 8 <= info.Size(); ++offset) { // the IDs sit at a firmware-specific place in the buffer
        FlashId id;
        std::copy(info.At(offset), info.At(offset) + id.size(), id.begin());
        if (!pNandDb->IsValidId(id.data(), id.size())) {
            continue;
        }

        const SFlashInfo decoded = pNandDb->Decode(id);
        if (decoded.tech.empty() && decoded.densityGbit == 0) {
            continue;
        }

        const bool known = std::any_of(result.banks.begin(), result.banks.end(), [&id](const SFlashBank& bank) {
            return bank.id == id;
        });
        if (!known) {
            AddBank(result, result.banks.size(), id.data());
        }
    }
}
