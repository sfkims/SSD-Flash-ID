#include "identify/NvmeIdentity.h"

#include "common/Lang.h"
#include "common/Text.h"

uint16_t CNvmeIdentity::Vendor() const {
    return m_data.U16(0);
}

uint16_t CNvmeIdentity::SubVendor() const {
    return m_data.U16(2);
}

std::string CNvmeIdentity::Serial() const {
    return m_data.Ascii(4, 20);
}

std::string CNvmeIdentity::Model() const {
    return m_data.Ascii(24, 40);
}

std::string CNvmeIdentity::Firmware() const {
    return m_data.Ascii(64, 8);
}

std::string CNvmeIdentity::Version() const {
    const uint32_t version = m_data.U32(80);
    if (version == 0) {
        return {};
    }

    std::string text = CText::Format("%u.%u", version >> 16, (version >> 8) & 0xFF);
    if (version & 0xFF) {
        text += CText::Format(".%u", version & 0xFF);
    }
    return text;
}

uint64_t CNvmeIdentity::HostMemoryBytes() const {
    return uint64_t(m_data.U32(272)) * 4096;
}

int CNvmeIdentity::WarningTemperature() const {
    const int kelvin = m_data.U16(266);
    return kelvin ? kelvin - 273 : 0;
}

int CNvmeIdentity::CriticalTemperature() const {
    const int kelvin = m_data.U16(268);
    return kelvin ? kelvin - 273 : 0;
}

void CNvmeIdentity::Describe(CPropertyGroup& group) const {
    group.Add(Tr("NVMe version", "Версия NVMe"), Version());
    group.Add("IEEE OUI", CText::Format("%02X-%02X-%02X", static_cast<unsigned>(m_data[75]), static_cast<unsigned>(m_data[74]), static_cast<unsigned>(m_data[73])));
    if (m_data[77] != 0 && m_data[77] < 20) {
        group.Add(Tr("Max transfer size", "Макс. размер передачи"), CText::Format("%u KiB", 4u << m_data[77]));
    }

    if (HostMemoryBytes() != 0) {
        const auto size = [](uint32_t pages) { // 4 KiB each
            return pages < 256 ? CText::Format("%u KiB", pages * 4) : CText::Format("%u MiB", pages / 256);
        };
        group.Add("Host Memory Buffer", size(m_data.U32(272)) + Tr(" (min ", " (мин. ") + size(m_data.U32(276)) + ")");
    }

    if (m_data.U64(280) != 0) {
        group.Add(Tr("NVM capacity", "Емкость NVM"), CText::Size(m_data.U64(280)));
    }

    group.Add(Tr("Namespaces, max", "Пространств имен, макс."), std::to_string(m_data.U32(516)));
    group.Add(Tr("Firmware slots", "Слотов прошивки"), std::to_string((m_data[260] >> 1) & 7));
    group.Add(Tr("Volatile write cache", "Кэш записи"), (m_data[525] & 1) ? Tr("yes", "есть") : Tr("no", "нет"));
    if (WarningTemperature() != 0) {
        group.Add(Tr("Temperature limits", "Пороги температуры"), CText::Format("%d / %d °C", WarningTemperature(), CriticalTemperature()));
    }

    group.Add(Tr("Power states", "Режимы питания"), PowerStates());
    group.Add(Tr("Admin features", "Функции Admin"), AdminFeatures());
    group.Add(Tr("I/O features", "Функции I/O"), CommandFeatures());
}

std::string CNvmeIdentity::PowerStates() const {
    std::string text;
    const int count = m_data[263] + 1;
    for (int i = 0; i < count && i < 32; ++i) {
        const size_t offset = 2048 + static_cast<size_t>(i) * 32;
        const double watts = m_data.U16(offset) * ((m_data[offset + 3] & 1) ? 0.0001 : 0.01);
        text += CText::Format("%sPS%d %.*f W", i ? ", " : "", i, watts < 0.1 ? 4 : 2, watts);
    }
    return text;
}

std::string CNvmeIdentity::AdminFeatures() const {
    static const char* const names[] = {
        "Security",
        "Format",
        "Firmware",
        "Namespace Management",
        "Self-test",
        "Directives",
        "NVMe-MI",
        "Virtualization"
    };
    return FlagList(m_data.U16(256), names, 8);
}

std::string CNvmeIdentity::CommandFeatures() const {
    static const char* const names[] = {
        "Compare",
        "Write Uncorrectable",
        "TRIM",
        "Write Zeroes",
        "Save/Select",
        "Reservations",
        "Timestamp",
        "Verify"
    };
    return FlagList(m_data.U16(520), names, 8);
}

std::string CNvmeIdentity::FlagList(unsigned bits, const char* const* pNames, int count) {
    std::string text;
    for (int i = 0; i < count; ++i) {
        if (bits & (1u << i)) {
            text += (text.empty() ? "" : ", ") + std::string(pNames[i]);
        }
    }
    return text;
}

int CNvmeNamespace::CurrentFormat() const {
    return m_data[26] & 0x0F;
}

unsigned CNvmeNamespace::SectorSize(int format) const {
    const unsigned shift = m_data[128 + static_cast<size_t>(format) * 4 + 2];
    return shift >= 9 && shift < 32 ? 1u << shift : 0;
}

uint64_t CNvmeNamespace::SizeBytes() const {
    return m_data.U64(0) * SectorSize(CurrentFormat());
}

void CNvmeNamespace::Describe(CPropertyGroup& group) const {
    const uint64_t sector = SectorSize(CurrentFormat());
    group.Add(Tr("Namespace size", "Размер пространства имен"), CText::Size(SizeBytes()));
    if (m_data.U64(16) != 0) {
        group.Add(Tr("Allocated (after TRIM)", "Занято (с учетом TRIM)"), CText::Size(m_data.U64(16) * sector));
    }

    std::string formats;
    for (int i = 0; i <= m_data[25] && i < 16; ++i) {
        const unsigned size = SectorSize(i);
        if (size != 0) {
            formats += CText::Format("%s%u%s", formats.empty() ? "" : ", ", size, i == CurrentFormat() ? "*" : "");
        }
    }

    group.Add(Tr("Sector sizes (* current)", "Размеры сектора (* текущий)"), formats);
}

bool CEffectsLog::Supports(uint8_t opcode) const {
    return (m_data.U32(static_cast<size_t>(opcode) * 4) & 1) != 0;
}

std::string CEffectsLog::VendorOpcodes() const {
    std::string text;
    for (unsigned opcode = 0xC0; opcode <= 0xFF; ++opcode) {
        if (Supports(static_cast<uint8_t>(opcode))) {
            text += CText::Format("%s%02X", text.empty() ? "" : " ", opcode);
        }
    }
    return text;
}
