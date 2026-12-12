#include "identify/AtaIdentity.h"

#include "common/Lang.h"
#include "common/Text.h"

uint16_t CAtaIdentity::Word(size_t index) const {
    return m_data.U16(index * 2);
}

std::string CAtaIdentity::Serial() const {
    return m_data.AtaString(20, 20);
}

std::string CAtaIdentity::Firmware() const {
    return m_data.AtaString(46, 8);
}

std::string CAtaIdentity::Model() const {
    return m_data.AtaString(54, 40);
}

uint64_t CAtaIdentity::SizeBytes() const {
    const bool lba48 = (Word(83) & 0x0400) != 0;
    const uint64_t sectors = lba48 ? m_data.U64(200) : m_data.U32(120);
    const bool largeSectors = (Word(106) & 0xD000) == 0x5000; // word is valid and sectors are larger than 512 bytes
    return sectors * (largeSectors ? uint64_t(m_data.U32(234)) * 2 : 512);
}

bool CAtaIdentity::IsHardDisk() const {
    return Word(217) >= 0x0401 && Word(217) != 0xFFFF;
}

std::string CAtaIdentity::LinkSpeed() const {
    const char* const speeds[] = {
        "",
        "1.5 Gb/s",
        "3 Gb/s",
        "6 Gb/s"
    };

    const unsigned supported = Word(76), current = (Word(77) >> 1) & 7;
    if (supported == 0 || supported == 0xFFFF) {
        return {};
    }

    const int best = (supported & 8) ? 3 : (supported & 4) ? 2 : 1;
    if (current >= 1 && current <= 3) {
        return CText::Format(Tr("%s (max %s)", "%s (макс. %s)"), speeds[current], speeds[best]);
    }
    return speeds[best];
}

void CAtaIdentity::Describe(CPropertyGroup& group) const {
    group.Add(Tr("SATA link", "Интерфейс SATA"), LinkSpeed());
    if (IsHardDisk()) {
        group.Add(Tr("Rotation rate", "Скорость вращения"), CText::Format("%u rpm", static_cast<unsigned>(Word(217))));
    }
    else if (Word(217) == 1) {
        group.Add(Tr("Type", "Тип"), "SSD");
    }

    static const char* const factors[] = {
        "",
        "5.25\"",
        "3.5\"",
        "2.5\"",
        "1.8\"",
        "< 1.8\"",
        "mSATA",
        "M.2",
        "MicroSSD",
        "CFast"
    };

    const unsigned factor = Word(168) & 0x0F;
    group.Add(Tr("Form factor", "Форм-фактор"), factor < 10 ? factors[factor] : "");
    group.Add("TRIM", (Word(169) & 1) ? Tr("yes", "есть") : Tr("no", "нет"));
    group.Add(Tr("Queue depth", "Глубина очереди"), std::to_string((Word(75) & 0x1F) + 1));
}

std::vector<SSmartAttribute> CSmartTable::Attributes() const {
    std::vector<SSmartAttribute> list;
    for (size_t i = 0; i < 30; ++i) {
        const size_t offset = 2 + i * 12;
        if (m_data[offset] == 0) {
            continue;
        }
        SSmartAttribute attribute;
        attribute.id = m_data[offset];
        attribute.value = m_data[offset + 3];
        attribute.worst = m_data[offset + 4];
        attribute.raw = m_data.U32(offset + 5) | (uint64_t(m_data.U16(offset + 9)) << 32);
        attribute.name = Name(attribute.id);
        list.push_back(attribute);
    }
    return list;
}

std::optional<uint64_t> CSmartTable::Raw(uint8_t id) const {
    for (const SSmartAttribute& attribute : Attributes()) {
        if (attribute.id == id) {
            return attribute.raw;
        }
    }
    return std::nullopt;
}

void CSmartTable::Describe(CPropertyGroup& group) const {
    for (const SSmartAttribute& attribute : Attributes()) {
        const std::string name = CText::Format("%02X %s", static_cast<unsigned>(attribute.id), attribute.name);
        group.Add(name, CText::Format("%s  (%d / %d)", CText::Number(attribute.raw).c_str(), attribute.value, attribute.worst));
    }
}

const char* CSmartTable::Name(uint8_t id) {
    struct SName {
        uint8_t id;
        const char* name;
    };

    static const SName names[] = {
        {1, "Raw Read Error Rate"},
        {5, "Reallocated Sectors"},
        {9, "Power-On Hours"},
        {12, "Power Cycles"},
        {160, "Uncorrectable Sectors"},
        {161, "Valid Spare Blocks"},
        {163, "Initial Invalid Blocks"},
        {164, "Total Erase Count"},
        {165, "Maximum Erase Count"},
        {166, "Minimum Erase Count"},
        {167, "Average Erase Count"},
        {168, "Rated Erase Count"},
        {169, "Remaining Life"},
        {170, "Available Reserved Space"},
        {171, "Program Fail Count"},
        {172, "Erase Fail Count"},
        {173, "Wear Leveling Count"},
        {174, "Unexpected Power Loss"},
        {175, "Program Fail Count"},
        {176, "Erase Fail Count"},
        {177, "Wear Leveling Count"},
        {181, "Program Fail Count"},
        {182, "Erase Fail Count"},
        {183, "Runtime Bad Blocks"},
        {184, "End-to-End Errors"},
        {187, "Uncorrectable Errors"},
        {192, "Unsafe Shutdowns"},
        {194, "Temperature"},
        {195, "Hardware ECC Recovered"},
        {196, "Reallocation Events"},
        {197, "Pending Sectors"},
        {198, "Offline Uncorrectable"},
        {199, "CRC Errors"},
        {202, "Life Remaining"},
        {206, "Write Error Rate"},
        {231, "SSD Life Left"},
        {232, "Available Reserved Space"},
        {233, "Media Wearout / NAND Writes"},
        {234, "NAND Reads"},
        {241, "Total Host Writes"},
        {242, "Total Host Reads"},
        {245, "TLC Writes"},
        {246, "Total Host Sector Writes"},
        {249, "NAND Writes"}
    };

    for (const SName& row : names) {
        if (row.id == id) {
            return row.name;
        }
    }
    return Tr("Vendor specific", "Вендорский атрибут");
}
