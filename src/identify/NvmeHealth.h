#pragma once

#include "common/Buffer.h"
#include "common/Property.h"

class CNvmeHealth {
public:
    static constexpr size_t kSize = 512;

    explicit CNvmeHealth(CBuffer data) : m_data(std::move(data)) { }

    uint8_t Warnings() const;
    int Temperature() const; // degrees Celsius
    int UsedPercent() const; // may exceed 100
    int SparePercent() const;
    uint64_t BytesRead() const;
    uint64_t BytesWritten() const;
    uint64_t PowerOnHours() const;
    uint64_t MediaErrors() const;

    void Describe(CPropertyGroup& group) const;

private:
    std::string WarningText() const;

    CBuffer m_data;
};
