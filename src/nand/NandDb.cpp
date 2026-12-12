#include "nand/NandDb.h"

#include "common/Buffer.h"
#include "common/Text.h"

#include <cstring>

namespace {
    struct SByteName {
        uint8_t key;
        const char* name;
    };

    struct SPattern {
        const char* name;
        uint8_t offset, length;
        uint8_t bytes[5];
    };

    #include "nand/NandTables.inc"

    struct SDensity {
        uint8_t code;
        int gbit;
    };

    const SDensity kDensityMicron[] = {
        {0x48, 16}, 
        {0x68, 32}, 
        {0x88, 64},
        {0xA8, 128}, 
        {0x64, 64},
        {0x84, 128},
        {0xA4, 256},
        {0xA3, 256},
        {0xB4, 384}, 
        {0xC4, 512},
        {0xC3, 512}, 
        {0xCC, 768},
        {0xD4, 1024},
        {0xD3, 1024},
        {0xE4, 2048},
        {0xE3, 2048},
        {0xF4, 4096},
        {0xF3, 4096},
    };
    const SDensity kDensityYmtc[] = {
        {0xC3, 256},
        {0xC4, 512},
        {0xC5, 1024},
        {0xC6, 2048}
    };
    const SDensity kDensityCommon[] = {
        {0xD7, 32},
        {0xDE, 64},
        {0x3A, 128},
        {0x3C, 256},
        {0x3E, 512},
        {0x48, 1024}
    };

    template <size_t N> const char* FindName(const SByteName (&table)[N], uint8_t key) {
        for (const SByteName& row : table) {
            if (row.key == key) {
                return row.name;
            }
        }
        return nullptr;
    }

    template <size_t N> const char* FindPattern(const SPattern (&table)[N], const FlashId& id) {
        for (const SPattern& row : table) {
            if (std::memcmp(id.data() + row.offset, row.bytes, row.length) == 0) {
                return row.name;
            }
        }
        return nullptr;
    }

    template <size_t N> int FindDensity(const SDensity (&table)[N], uint8_t code) {
        for (const SDensity& row : table) {
            if (row.code == code) {
                return row.gbit;
            }
        }
        return 0;
    }
}

const char* CNandDb::Manufacturer(uint8_t id) const {
    return FindName(kManufacturers, id);
}

SFlashInfo CNandDb::Decode(const FlashId& id) const {
    SFlashInfo info;
    const char* pMaker = Manufacturer(id[0]);
    if (!pMaker) {
        info.manufacturer = CText::Format("Unknown(0x%02X)", static_cast<unsigned>(id[0]));
        return info;
    }

    info.manufacturer = pMaker;
    info.cell = CellType(id);
    info.page = PageSize(id);
    info.dies = 1 << (id[2] & 3);

    const char* pTech = nullptr;
    switch (id[0]) {
        case 0x2C: // Micron
        case 0x89: // Intel
        case 0xB5: { // Spectek
            pTech = FindPattern(kMicronIntelSpectek, id);
            if (!IsSolidigmLayout(id)) {
                info.densityGbit = FindDensity(kDensityMicron, id[1]);
            }
            break;
        }
        case 0x9B: { // YMTC
            info.tech = YmtcTech(id);
            info.densityGbit = FindDensity(kDensityYmtc, id[1]);
            break;
        }
        case 0x98: // Toshiba/Kioxia
        case 0x45: { // SanDisk
            pTech = FindName(kToshibaSandisk, id[5] & 0x27);
            info.densityGbit = FindDensity(kDensityCommon, id[1]);
            break;
        }
        case 0xAD: { // SK Hynix
            pTech = FindName(kHynix, id[5]);
            info.densityGbit = FindDensity(kDensityCommon, id[1]);
            break;
        }
        case 0xEC: {// Samsung
            pTech = FindName(kSamsungRaw, id[5]);
            if (!pTech) {
                pTech = FindName(kSamsungMasked, id[5] & 0x7F);
            }
            info.densityGbit = FindDensity(kDensityCommon, id[1]);
            break;
        }
        default: {
            break;
        }
    }

    if (pTech) {
        info.tech = pTech;
    }
    return info;
}

bool CNandDb::IsValidId(const uint8_t* pData, size_t length) const {
    if (length < 6 || CBuffer::IsBlank(pData, length) || !Manufacturer(pData[0])) {
        return false;
    }

    if (pData[1] == 0x00 || pData[1] == 0xFF || pData[1] == pData[0]) {
        return false;
    }

    // All known IDs also have data in bytes 2 and 3.
    if (CBuffer::IsBlank(pData + 2, 2)) {
        return false;
    }

    size_t printable = 0;
    for (size_t i = 0; i < length; ++i) {
        printable += pData[i] >= 0x20 && pData[i] <= 0x7E;
    }
    return printable < length;
}

std::string CNandDb::ToString(const FlashId& id) {
    std::string out;
    for (const uint8_t b : id) {
        out += CText::Format("%s0x%02x", out.empty() ? "" : ",", static_cast<unsigned>(b));
    }
    return out;
}

// Parts with byte 1 = 05h/09h (Intel/Solidigm 192L) shift the cell type by one.
bool CNandDb::IsSolidigmLayout(const FlashId& id) {
    return (id[0] == 0x2C || id[0] == 0x89 || id[0] == 0xB5) && (id[1] == 0x05 || id[1] == 0x09);
}

const char* CNandDb::CellType(const FlashId& id) {
    static const char* const common[4] = {
        "SLC",
        "MLC",
        "TLC",
        "QLC"
    };
    static const char* const solidigm[4] = {
        "",
        "TLC",
        "QLC",
        "PLC"
    };

    const int bits = (id[2] >> 2) & 3;
    if (IsSolidigmLayout(id)) {
        return solidigm[bits];
    }

    const uint8_t x2_6070[5] = { // YMTC QLC that reports TLC
        0x9B,
        0xD5,
        0x58,
        0x8D,
        0x20
    };

    if (std::memcmp(id.data(), x2_6070, sizeof x2_6070) == 0) {
        return "QLC";
    }
    return common[bits];
}

const char* CNandDb::PageSize(const FlashId& id) {
    static const char* const sizes[4] = {
        "2k",
        "4k",
        "8k",
        "16k"
    };

    switch (id[0]) {
        case 0x98:
        case 0x45:
        case 0xEC:
        case 0xAD: {
            return sizes[id[3] & 3];
        }
        case 0x9B: {
            return (id[3] & 1) ? "16k" : "8k";
        }
        default: {
            return "";
        }
    }
}

std::string CNandDb::YmtcTech(const FlashId& id) {
    static const char* const generations[8] = {
        "",
        "3dv2-64L",
        "3dv3-128L",
        "3dv4",
        "3dv5",
        "",
        "",
        ""
    };

    std::string out = generations[(id[4] >> 4) & 7];
    if (const char* pPart = FindPattern(kYmtc, id)) {
        out += pPart;
    }
    return out;
}

std::string SFlashInfo::Description() const {
    std::string out = manufacturer;
    for (const std::string* pPart : {&tech, &cell, &page}) {
        if (!pPart->empty()) {
            out += " " + *pPart;
        }
    }
    return out;
}

std::string SFlashInfo::Density() const {
    if (densityGbit <= 0) {
        return {};
    }

    if (densityGbit % 1024 == 0) {
        return CText::Format("%d Tb", densityGbit / 1024);
    }
    return CText::Format("%d Gb", densityGbit);
}
