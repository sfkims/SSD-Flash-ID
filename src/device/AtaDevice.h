#pragma once

#include "common/Buffer.h"
#include "common/Result.h"
#include "device/Tracer.h"

enum class EAtaProtocol {
    NonData,
    PioIn,
    PioOut,
    DmaIn
};

struct SAtaTaskfile {
    uint8_t command = 0, features = 0, count = 0;
    uint8_t lbaLow = 0, lbaMid = 0, lbaHigh = 0, device = 0;

    bool ext = false;
    uint8_t prevFeatures = 0, prevCount = 0, prevLbaLow = 0, prevLbaMid = 0, prevLbaHigh = 0;
};

class CAtaDevice {
public:
    virtual ~CAtaDevice() = default;

    void SetTracer(CTracer* pTracer) {
        m_pTracer = pTracer;
    }

    CResult PioIn(const SAtaTaskfile& taskfile, CBuffer& buffer);
    CResult DmaIn(const SAtaTaskfile& taskfile, CBuffer& buffer);
    CResult PioOut(const SAtaTaskfile& taskfile, const CBuffer& buffer);
    CResult NoData(const SAtaTaskfile& taskfile);

    CResult Identify(CBuffer& buffer);  // IDENTIFY DEVICE, 512 bytes
    CResult SmartData(CBuffer& buffer); // SMART READ DATA, 512 bytes

protected:
    virtual CResult DoExecute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) = 0;

private:
    CResult Execute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size);
    CResult In(EAtaProtocol protocol, const SAtaTaskfile& taskfile, CBuffer& buffer);

    CTracer* m_pTracer = nullptr;
};

class CSatCommand {
public:
    CSatCommand(EAtaProtocol protocol, const SAtaTaskfile& taskfile);

    const uint8_t* Cdb() const {
        return m_cdb;
    }
    static constexpr uint8_t kCdbSize = 16;

    CResult Check(uint8_t scsiStatus, const uint8_t* pSense, size_t senseSize) const;

private:
    uint8_t m_cdb[kCdbSize] = {};
    unsigned m_command;
};
