#pragma once

#include "common/Buffer.h"
#include "common/Property.h"

#include <optional>

class CAtaIdentity {
public:
    static constexpr size_t kSize = 512;

    explicit CAtaIdentity(CBuffer data) : m_data(std::move(data)) { }

    std::string Serial() const;
    std::string Model() const;
    std::string Firmware() const;
    uint64_t SizeBytes() const;
    bool IsHardDisk() const; // reports a rotation rate

    void Describe(CPropertyGroup& group) const;

    const CBuffer& Data() const {
        return m_data;
    }

private:
    uint16_t Word(size_t index) const;
    std::string LinkSpeed() const;

    CBuffer m_data;
};

struct SSmartAttribute {
    uint8_t id = 0;
    uint8_t value = 0;
    uint8_t worst = 0;
    uint64_t raw = 0;
    const char* name = "";
};

class CSmartTable {
public:
    static constexpr size_t kSize = 512;

    explicit CSmartTable(CBuffer data) : m_data(std::move(data)) { }

    std::vector<SSmartAttribute> Attributes() const;
    std::optional<uint64_t> Raw(uint8_t id) const; // raw value of one attribute
    void Describe(CPropertyGroup& group) const;

private:
    static const char* Name(uint8_t id);

    CBuffer m_data;
};
