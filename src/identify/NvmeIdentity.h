#pragma once

#include "common/Buffer.h"
#include "common/Property.h"

class CNvmeIdentity {
public:
    static constexpr size_t kSize = 4096;

    explicit CNvmeIdentity(CBuffer data) : m_data(std::move(data)) { }

    uint16_t Vendor() const;
    uint16_t SubVendor() const;
    std::string Serial() const;
    std::string Model() const;
    std::string Firmware() const;
    std::string Version() const;
    uint64_t HostMemoryBytes() const; // preferred Host Memory Buffer size, 0 = not used
    int WarningTemperature() const;   // degrees Celsius, 0 = not reported
    int CriticalTemperature() const;

    void Describe(CPropertyGroup& group) const;

private:
    std::string PowerStates() const;
    std::string AdminFeatures() const;
    std::string CommandFeatures() const;
    static std::string FlagList(unsigned bits, const char* const* pNames, int count);

    CBuffer m_data;
};

class CNvmeNamespace {
public:
    static constexpr size_t kSize = 4096;

    explicit CNvmeNamespace(CBuffer data) : m_data(std::move(data)) { }

    uint64_t SizeBytes() const;
    void Describe(CPropertyGroup& group) const;

private:
    unsigned SectorSize(int format) const;
    int CurrentFormat() const;

    CBuffer m_data;
};

class CEffectsLog {
public:
    static constexpr size_t kSize = 4096;

    explicit CEffectsLog(CBuffer data) : m_data(std::move(data)) { }

    bool Supports(uint8_t opcode) const;
    std::string VendorOpcodes() const; // "C0 C1 C2"

private:
    CBuffer m_data;
};
