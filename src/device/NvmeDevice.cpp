#include "device/NvmeDevice.h"

#include "common/Text.h"

CResult CNvmeDevice::Read(const SNvmeCommand& command, CBuffer& buffer) {
    const CResult result = Admin(EDirection::FromDevice, command, buffer.Data(), buffer.Size());
    if (result && m_pTracer) {
        m_pTracer->AddDump(CText::Format("NVMe %02Xh CDW12=%08Xh CDW13=%08Xh", static_cast<unsigned>(command.opcode), command.cdw12, command.cdw13), buffer);
    }
    return result;
}

CResult CNvmeDevice::Write(const SNvmeCommand& command, const CBuffer& buffer) {
    return Admin(EDirection::ToDevice, command, const_cast<uint8_t*>(buffer.Data()), buffer.Size());
}

CResult CNvmeDevice::NoData(const SNvmeCommand& command) {
    return Admin(EDirection::NoData, command, nullptr, 0);
}

CResult CNvmeDevice::Identify(uint8_t cns, uint32_t nsid, CBuffer& buffer) {
    const CResult result = DoIdentify(cns, nsid, buffer);
    Trace(CText::Format("NVMe Identify CNS=%02Xh NSID=%u", static_cast<unsigned>(cns), nsid), result);
    if (result && m_pTracer) {
        m_pTracer->AddDump(CText::Format("Identify CNS=%02Xh", static_cast<unsigned>(cns)), buffer);
    }
    return result;
}

CResult CNvmeDevice::LogPage(uint8_t page, CBuffer& buffer) {
    const CResult result = DoLogPage(page, buffer);
    Trace(CText::Format("NVMe Get Log Page %02Xh", static_cast<unsigned>(page)), result);
    if (result && m_pTracer) {
        m_pTracer->AddDump(CText::Format("Log Page %02Xh", static_cast<unsigned>(page)), buffer);
    }
    return result;
}

CResult CNvmeDevice::Admin(EDirection direction, const SNvmeCommand& command, uint8_t* pData, size_t size) {
    static const char* const names[] = {
        "no data",
        "read",
        "write"
    };

    const CResult result = DoAdmin(direction, command, pData, size);
    Trace(CText::Format("NVMe %02Xh %s %u B  CDW10=%08X CDW12=%08X CDW13=%08X CDW14=%08X CDW15=%08X",
        static_cast<unsigned>(command.opcode), names[static_cast<int>(direction)], static_cast<unsigned>(size),
        command.cdw10, command.cdw12, command.cdw13, command.cdw14, command.cdw15),
        result);
    return result;
}

void CNvmeDevice::Trace(const std::string& what, const CResult& result) {
    if (m_pTracer) {
        m_pTracer->Log(what + "  ->  " + (result ? "OK" : result.Error()));
    }
}

std::string CNvmeDevice::StatusText(uint32_t status) {
    const unsigned code = status & 0xFF, type = (status >> 8) & 0x7;
    const char* pText = "";
    if (type == 0) {
        switch (code) {
            case 0x01: {
                pText = " - Invalid Command Opcode";
                break;
            }
            case 0x02: {
                pText = " - Invalid Field in Command";
                break;
            }
            case 0x04: {
                pText = " - Data Transfer Error";
                break;
            }
            case 0x06: {
                pText = " - Internal Error";
                break;
            }
            case 0x07: {
                pText = " - Command Aborted";
                break;
            }
            case 0x0B: {
                pText = " - Invalid Namespace or Format";
                break;
            }
            case 0x0C: {
                pText = " - Command Sequence Error";
                break;
            }
            default: break;
        }
    }
    else if (type == 7) {
        pText = " - Vendor Specific";
    }
    return CText::Format("NVMe status SCT=%u SC=%02Xh%s", type, code, pText);
}
