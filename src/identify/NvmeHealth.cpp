#include "identify/NvmeHealth.h"

#include "common/Lang.h"
#include "common/Text.h"

namespace {
    constexpr uint64_t kDataUnit = 512 * 1000;
}

uint8_t CNvmeHealth::Warnings() const {
    return m_data[0];
}

int CNvmeHealth::Temperature() const {
    return m_data.U16(1) - 273;
}

int CNvmeHealth::UsedPercent() const {
    return m_data[5];
}

int CNvmeHealth::SparePercent() const {
    return m_data[3];
}

uint64_t CNvmeHealth::BytesRead() const {
    return m_data.U64(32) * kDataUnit;
}

uint64_t CNvmeHealth::BytesWritten() const {
    return m_data.U64(48) * kDataUnit;
}

uint64_t CNvmeHealth::PowerOnHours() const {
    return m_data.U64(128);
}

uint64_t CNvmeHealth::MediaErrors() const {
    return m_data.U64(160);
}

std::string CNvmeHealth::WarningText() const {
    if (Warnings() == 0) {
        return Tr("none", "нет");
    }

    const char* const names[] = {
        Tr("spare is low", "мало резервных блоков"),
        Tr("temperature", "температура"),
        Tr("reliability degraded", "надежность снижена"),
        Tr("read-only mode", "режим только чтения"),
        Tr("backup power failed", "сбой резервного питания")
    };

    std::string text;
    for (int i = 0; i < 5; ++i) {
        if (Warnings() & (1 << i)) {
            text += (text.empty() ? "" : ", ") + std::string(names[i]);
        }
    }
    return text;
}

void CNvmeHealth::Describe(CPropertyGroup& group) const {
    group.Add(Tr("Critical warnings", "Критические предупреждения"), WarningText());
    group.Add(Tr("Temperature", "Температура"), CText::Format("%d °C", Temperature()));
    for (size_t i = 0; i < 8; ++i) {
        const int kelvin = m_data.U16(200 + i * 2);
        if (kelvin != 0) {
            group.Add(CText::Format(Tr("Sensor %d", "Датчик %d"), static_cast<int>(i) + 1), CText::Format("%d °C", kelvin - 273));
        }
    }

    group.Add(Tr("Endurance used", "Износ"), CText::Format("%d %%", UsedPercent()));
    group.Add(Tr("Available spare", "Резерв"), CText::Format(Tr("%d %% (threshold %d %%)", "%d %% (порог %d %%)"), SparePercent(), static_cast<int>(m_data[4])));
    group.Add(Tr("Data read", "Прочитано"), CText::Size(BytesRead()));
    group.Add(Tr("Data written", "Записано"), CText::Size(BytesWritten()));
    group.Add(Tr("Read commands", "Команд чтения"), CText::Number(m_data.U64(64)));
    group.Add(Tr("Write commands", "Команд записи"), CText::Number(m_data.U64(80)));
    group.Add(Tr("Power-on hours", "Часов работы"), CText::Number(PowerOnHours()));
    group.Add(Tr("Power cycles", "Включений"), CText::Number(m_data.U64(112)));
    group.Add(Tr("Unsafe shutdowns", "Небезопасных отключений"), CText::Number(m_data.U64(144)));
    group.Add(Tr("Media errors", "Ошибок носителя"), CText::Number(MediaErrors()));
    group.Add(Tr("Error log entries", "Записей в журнале ошибок"), CText::Number(m_data.U64(176)));
    group.Add(Tr("Overheated, minutes", "Перегрев, минут"), CText::Format("%u / %u", m_data.U32(192), m_data.U32(196)));
}
