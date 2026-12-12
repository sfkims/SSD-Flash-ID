#include "platform/WinAtaDevice.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "platform/WinText.h"

#include <cstddef>
#include <cstring>

#include <winioctl.h>
#include <ntddscsi.h>

namespace {
    constexpr ULONG kTimeoutSeconds = 10;
}

CResult CWinAtaDevice::DoExecute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) {
    ATA_PASS_THROUGH_EX request = {};
    CBuffer buffer(sizeof request + size);
    request.Length = sizeof request;
    request.AtaFlags = ATA_FLAGS_DRDY_REQUIRED;
    request.DataTransferLength = static_cast<ULONG>(size);
    request.TimeOutValue = kTimeoutSeconds;
    request.DataBufferOffset = sizeof request;

    switch (protocol) {
        case EAtaProtocol::NonData: {
            break;
        }
        case EAtaProtocol::PioIn: {
            request.AtaFlags |= ATA_FLAGS_DATA_IN;
            break;
        }
        case EAtaProtocol::DmaIn: {
            request.AtaFlags |= ATA_FLAGS_DATA_IN | ATA_FLAGS_USE_DMA;
            break;
        }
        case EAtaProtocol::PioOut: {
            request.AtaFlags |= ATA_FLAGS_DATA_OUT;
            std::memcpy(buffer.Data() + sizeof request, pData, size);
            break;
        }
    }

    request.CurrentTaskFile[0] = taskfile.features;
    request.CurrentTaskFile[1] = taskfile.count;
    request.CurrentTaskFile[2] = taskfile.lbaLow;
    request.CurrentTaskFile[3] = taskfile.lbaMid;
    request.CurrentTaskFile[4] = taskfile.lbaHigh;
    request.CurrentTaskFile[5] = taskfile.device;
    request.CurrentTaskFile[6] = taskfile.command;

    if (taskfile.ext) {
        request.AtaFlags |= ATA_FLAGS_48BIT_COMMAND;
        request.PreviousTaskFile[0] = taskfile.prevFeatures;
        request.PreviousTaskFile[1] = taskfile.prevCount;
        request.PreviousTaskFile[2] = taskfile.prevLbaLow;
        request.PreviousTaskFile[3] = taskfile.prevLbaMid;
        request.PreviousTaskFile[4] = taskfile.prevLbaHigh;
    }

    std::memcpy(buffer.Data(), &request, sizeof request);

    const DWORD total = static_cast<DWORD>(buffer.Size());
    if (!m_handle.Ioctl(IOCTL_ATA_PASS_THROUGH, buffer.Data(), total, buffer.Data(), total)) {
        return CResult::Fail(CWinText::LastError());
    }

    std::memcpy(&request, buffer.Data(), sizeof request);

    const unsigned error = request.CurrentTaskFile[0], status = request.CurrentTaskFile[6];
    if (status & 0x21) { // ERR or DF
        return CResult::Fail(CText::Format(Tr("ATA command %02Xh failed: status=%02Xh, error=%02Xh", "ATA-команда %02Xh завершилась ошибкой: status=%02Xh, error=%02Xh"), static_cast<unsigned>(taskfile.command), status, error));
    }

    if (protocol == EAtaProtocol::PioIn || protocol == EAtaProtocol::DmaIn) {
        std::memcpy(pData, buffer.At(sizeof request), size);
    }
    return CResult::Ok();
}

CResult CWinSatDevice::DoExecute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) {
    struct SRequest {
        SCSI_PASS_THROUGH_DIRECT header;
        ULONG align;
        UCHAR sense[32];
    };

    const CSatCommand command(protocol, taskfile);
    SRequest request = {};
    request.header.Length = sizeof request.header;
    request.header.CdbLength = CSatCommand::kCdbSize;
    request.header.SenseInfoLength = sizeof request.sense;
    request.header.SenseInfoOffset = offsetof(SRequest, sense);
    request.header.DataTransferLength = static_cast<ULONG>(size);
    request.header.DataBuffer = pData;
    request.header.TimeOutValue = kTimeoutSeconds;
    std::memcpy(request.header.Cdb, command.Cdb(), CSatCommand::kCdbSize);

    if (protocol == EAtaProtocol::NonData) {
        request.header.DataIn = SCSI_IOCTL_DATA_UNSPECIFIED;
    }
    else if (protocol == EAtaProtocol::PioOut) {
        request.header.DataIn = SCSI_IOCTL_DATA_OUT;
    }
    else {
        request.header.DataIn = SCSI_IOCTL_DATA_IN;
    }

    if (!m_handle.Ioctl(IOCTL_SCSI_PASS_THROUGH_DIRECT, &request, sizeof request, &request, sizeof request)) {
        return CResult::Fail(CWinText::LastError());
    }
    return command.Check(request.header.ScsiStatus, request.sense, request.header.SenseInfoLength);
}
