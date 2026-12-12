#include "platform/WinNvmeDevice.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "platform/WinText.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace {
    constexpr DWORD kIoctlQueryProperty = 0x002D1400;   // IOCTL_STORAGE_QUERY_PROPERTY
    constexpr DWORD kIoctlProtocolCommand = 0x002DD3C0; // IOCTL_STORAGE_PROTOCOL_COMMAND
    constexpr DWORD kProtocolNvme = 3;                  // ProtocolTypeNvme
    constexpr DWORD kAdapterProperty = 49;              // StorageAdapterProtocolSpecificProperty
    constexpr DWORD kDeviceProperty = 50;               // StorageDeviceProtocolSpecificProperty
    constexpr DWORD kDataIdentify = 1;                  // NVMeDataTypeIdentify
    constexpr DWORD kDataLogPage = 2;                   // NVMeDataTypeLogPage
    constexpr DWORD kTimeoutSeconds = 10;

    struct SProtocolQuery { // STORAGE_PROPERTY_QUERY + STORAGE_PROTOCOL_SPECIFIC_DATA
        DWORD propertyId, queryType;
        DWORD protocolType, dataType, requestValue, requestSubValue;
        DWORD dataOffset, dataLength;
        DWORD fixedReturnData, subValue2, subValue3, subValue4;
    };

    static_assert(sizeof(SProtocolQuery) == 48, "must match the Windows layout");

    struct SProtocolCommand { // STORAGE_PROTOCOL_COMMAND + command + error info
        DWORD version, length, protocolType, flags;
        DWORD returnStatus, errorCode;
        DWORD commandLength, errorInfoLength, toDeviceLength, fromDeviceLength;
        DWORD timeout;
        DWORD errorInfoOffset, toDeviceOffset, fromDeviceOffset;
        DWORD commandSpecific, reserved0, fixedReturnData, reserved1[3];
        uint8_t command[64];
        uint8_t errorInfo[64];
    };

    static_assert(offsetof(SProtocolCommand, command) == 80 && sizeof(SProtocolCommand) == 208, "must match the Windows layout");
}

CResult CWinNvmeDevice::Query(DWORD property, DWORD dataType, DWORD value, DWORD subValue, uint8_t* pData, size_t size) {
    SProtocolQuery query = {};
    query.propertyId = property;
    query.protocolType = kProtocolNvme;
    query.dataType = dataType;
    query.requestValue = value;
    query.requestSubValue = subValue;
    query.dataOffset = static_cast<DWORD>(sizeof(SProtocolQuery) - offsetof(SProtocolQuery, protocolType));
    query.dataLength = static_cast<DWORD>(size);

    CBuffer buffer(sizeof query + size);
    std::memcpy(buffer.Data(), &query, sizeof query);
    const DWORD total = static_cast<DWORD>(buffer.Size());
    if (!m_handle.Ioctl(kIoctlQueryProperty, buffer.Data(), total, buffer.Data(), total)) {
        return CResult::Fail(CWinText::LastError());
    }

    std::memcpy(pData, buffer.At(sizeof query), size);
    return CResult::Ok();
}

CResult CWinNvmeDevice::DoIdentify(uint8_t cns, uint32_t nsid, CBuffer& buffer) {
    const DWORD property = cns == 0 ? kDeviceProperty : kAdapterProperty; // CNS 00h describes a namespace
    return Query(property, kDataIdentify, cns, nsid, buffer.Data(), buffer.Size());
}

CResult CWinNvmeDevice::DoLogPage(uint8_t page, CBuffer& buffer) {
    if (Query(kAdapterProperty, kDataLogPage, page, 0, buffer.Data(), buffer.Size())) {
        return CResult::Ok();
    }

    constexpr size_t kChunk = 512; // some driver versions only return logs in pieces
    for (size_t offset = 0; offset < buffer.Size(); offset += kChunk) {
        const size_t size = std::min(kChunk, buffer.Size() - offset);
        if (CResult r = Query(kAdapterProperty, kDataLogPage, page, static_cast<DWORD>(offset), buffer.Data() + offset, size); !r) {
            return r;
        }
    }
    return CResult::Ok();
}

CResult CWinNvmeDevice::DoAdmin(EDirection direction, const SNvmeCommand& command, uint8_t* pData, size_t size) {
    if (!m_canSendCommands) {
        return CResult::Fail(Tr("administrator rights are required to send vendor commands", "для вендорских команд нужны права администратора"));
    }

    SProtocolCommand request = {};
    request.version = 1;
    request.length = 84; // sizeof(STORAGE_PROTOCOL_COMMAND)
    request.protocolType = kProtocolNvme;
    request.flags = 0x80000000; // STORAGE_PROTOCOL_COMMAND_FLAG_ADAPTER_REQUEST
    request.commandLength = sizeof request.command;
    request.errorInfoLength = sizeof request.errorInfo;
    request.errorInfoOffset = static_cast<DWORD>(offsetof(SProtocolCommand, errorInfo));
    request.timeout = kTimeoutSeconds;
    request.commandSpecific = 1; // STORAGE_PROTOCOL_SPECIFIC_NVME_ADMIN_COMMAND

    const uint32_t entry[16] = {
        command.opcode, command.nsid, 0, 0, 0, 0, 0, 0, 0, 0,
        command.cdw10, command.cdw11, command.cdw12, command.cdw13, command.cdw14, command.cdw15
    };

    std::memcpy(request.command, entry, sizeof entry);

    CBuffer buffer(sizeof request + size);
    if (direction == EDirection::FromDevice) {
        request.fromDeviceOffset = sizeof request;
        request.fromDeviceLength = static_cast<DWORD>(size);
    }
    else if (direction == EDirection::ToDevice) {
        request.toDeviceOffset = sizeof request;
        request.toDeviceLength = static_cast<DWORD>(size);
        std::memcpy(buffer.Data() + sizeof request, pData, size);
    }

    std::memcpy(buffer.Data(), &request, sizeof request);

    const DWORD total = static_cast<DWORD>(buffer.Size());
    const bool sent = m_handle.Ioctl(kIoctlProtocolCommand, buffer.Data(), total, buffer.Data(), total);
    const DWORD error = sent ? ERROR_SUCCESS : GetLastError();
    std::memcpy(&request, buffer.Data(), sizeof request);

    if (!sent) {
        std::string text = CWinText::Error(error);
        if (request.errorCode != 0) {
            text += ", " + DriverStatus(request.errorCode);
        }
        return CResult::Fail(text);
    }

    if (request.returnStatus > 1) { // neither PENDING nor SUCCESS
        return CResult::Fail(CText::Format(Tr("the drive rejected the command (%lu), %s", "диск отклонил команду (%lu), %s"),
            static_cast<unsigned long>(request.returnStatus), DriverStatus(request.errorCode).c_str()));
    }

    if (direction == EDirection::FromDevice) {
        std::memcpy(pData, buffer.At(sizeof request), size);
    }
    return CResult::Ok();
}

std::string CWinNvmeDevice::DriverStatus(DWORD errorCode) {
    const std::string text = StatusText(errorCode >> 1); // bit 0 is the phase tag
    return CText::Format("%s [%03lXh]", text.c_str(), static_cast<unsigned long>(errorCode));
}
