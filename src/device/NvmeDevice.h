#pragma once

#include "common/Buffer.h"
#include "common/Result.h"
#include "device/Tracer.h"

enum class EDirection {
    NoData,
    FromDevice,
    ToDevice
};

struct SNvmeCommand {
    uint8_t opcode = 0;
    uint32_t nsid = 0;
    uint32_t cdw10 = 0, cdw11 = 0, cdw12 = 0, cdw13 = 0, cdw14 = 0, cdw15 = 0;
};

class CNvmeDevice {
public:
    virtual ~CNvmeDevice() = default;

    void SetTracer(CTracer* pTracer) {
        m_pTracer = pTracer;
    }

    CResult Read(const SNvmeCommand& command, CBuffer& buffer);
    CResult Write(const SNvmeCommand& command, const CBuffer& buffer);
    CResult NoData(const SNvmeCommand& command);

    CResult Identify(uint8_t cns, uint32_t nsid, CBuffer& buffer);
    CResult LogPage(uint8_t page, CBuffer& buffer);

    static std::string StatusText(uint32_t status); // SCT/SC without the phase bit

protected:
    virtual CResult DoAdmin(EDirection direction, const SNvmeCommand& command, uint8_t* pData, size_t size) = 0;
    virtual CResult DoIdentify(uint8_t cns, uint32_t nsid, CBuffer& buffer) = 0;
    virtual CResult DoLogPage(uint8_t page, CBuffer& buffer) = 0;

private:
    CResult Admin(EDirection direction, const SNvmeCommand& command, uint8_t* pData, size_t size);
    void Trace(const std::string& what, const CResult& result);

    CTracer* m_pTracer = nullptr;
};
