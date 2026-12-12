#include "device/AtaDevice.h"

#include "common/Lang.h"
#include "common/Text.h"

CResult CAtaDevice::PioIn(const SAtaTaskfile& taskfile, CBuffer& buffer) {
    return In(EAtaProtocol::PioIn, taskfile, buffer);
}

CResult CAtaDevice::DmaIn(const SAtaTaskfile& taskfile, CBuffer& buffer) {
    return In(EAtaProtocol::DmaIn, taskfile, buffer);
}

CResult CAtaDevice::PioOut(const SAtaTaskfile& taskfile, const CBuffer& buffer) {
    return Execute(EAtaProtocol::PioOut, taskfile, const_cast<uint8_t*>(buffer.Data()), buffer.Size());
}

CResult CAtaDevice::NoData(const SAtaTaskfile& taskfile) {
    return Execute(EAtaProtocol::NonData, taskfile, nullptr, 0);
}

CResult CAtaDevice::Identify(CBuffer& buffer) {
    SAtaTaskfile taskfile;
    taskfile.command = 0xEC;
    taskfile.count = 1;
    taskfile.device = 0xE0;
    return PioIn(taskfile, buffer);
}

CResult CAtaDevice::SmartData(CBuffer& buffer) {
    SAtaTaskfile taskfile;
    taskfile.command = 0xB0;
    taskfile.features = 0xD0;
    taskfile.count = 1;
    taskfile.lbaMid = 0x4F;
    taskfile.lbaHigh = 0xC2;
    taskfile.device = 0xE0;
    return PioIn(taskfile, buffer);
}

CResult CAtaDevice::In(EAtaProtocol protocol, const SAtaTaskfile& taskfile, CBuffer& buffer) {
    const CResult result = Execute(protocol, taskfile, buffer.Data(), buffer.Size());
    if (result && m_pTracer) {
        m_pTracer->AddDump(CText::Format("ATA %02Xh features=%02Xh LBA=%02X%02X%02Xh", static_cast<unsigned>(taskfile.command),
            static_cast<unsigned>(taskfile.features), static_cast<unsigned>(taskfile.lbaHigh),
            static_cast<unsigned>(taskfile.lbaMid), static_cast<unsigned>(taskfile.lbaLow)),
            buffer);
    }
    return result;
}

CResult CAtaDevice::Execute(EAtaProtocol protocol, const SAtaTaskfile& taskfile, uint8_t* pData, size_t size) {
    static const char* const names[] = {"no data", "PIO read", "PIO write", "DMA read"};
    const CResult result = DoExecute(protocol, taskfile, pData, size);
    if (m_pTracer) {
        m_pTracer->Log(CText::Format("ATA %02Xh %s %u B  features=%02X count=%02X LBA=%02X%02X%02X  ->  %s",
            static_cast<unsigned>(taskfile.command), names[static_cast<int>(protocol)],
            static_cast<unsigned>(size), static_cast<unsigned>(taskfile.features),
            static_cast<unsigned>(taskfile.count), static_cast<unsigned>(taskfile.lbaHigh),
            static_cast<unsigned>(taskfile.lbaMid), static_cast<unsigned>(taskfile.lbaLow),
            result ? "OK" : result.Error().c_str()));
    }
    return result;
}

CSatCommand::CSatCommand(EAtaProtocol protocol, const SAtaTaskfile& taskfile) : m_command(taskfile.command) {
    uint8_t mode = 3, flags = 0x20; // CK_COND=1: always return the ATA registers
    switch (protocol) {
        case EAtaProtocol::NonData: {
            break;
        }
        case EAtaProtocol::PioIn: {
            mode = 4;
            flags = 0x2E;
            break;
        }
        case EAtaProtocol::PioOut: {
            mode = 5;
            flags = 0x26;
            break;
        }
        case EAtaProtocol::DmaIn: {
            mode = 6;
            flags = 0x2E;
            break;
        }
    }

    m_cdb[0] = 0x85;
    m_cdb[1] = static_cast<uint8_t>((mode << 1) | (taskfile.ext ? 1 : 0));
    m_cdb[2] = flags;
    m_cdb[4] = taskfile.features;
    m_cdb[6] = taskfile.count;
    m_cdb[8] = taskfile.lbaLow;
    m_cdb[10] = taskfile.lbaMid;
    m_cdb[12] = taskfile.lbaHigh;
    m_cdb[13] = taskfile.device;
    m_cdb[14] = taskfile.command;

    if (taskfile.ext) {
        m_cdb[3] = taskfile.prevFeatures;
        m_cdb[5] = taskfile.prevCount;
        m_cdb[7] = taskfile.prevLbaLow;
        m_cdb[9] = taskfile.prevLbaMid;
        m_cdb[11] = taskfile.prevLbaHigh;
    }
}

CResult CSatCommand::Check(uint8_t scsiStatus, const uint8_t* pSense, size_t senseSize) const {
    unsigned key = 0, asc = 0, ascq = 0;
    const uint8_t format = senseSize > 0 ? pSense[0] & 0x7F : 0;
    if (senseSize >= 8 && (format == 0x72 || format == 0x73)) { // descriptor format
        key = pSense[1] & 0x0F;
        asc = pSense[2];
        ascq = pSense[3];

        if (senseSize >= 22 && pSense[8] == 0x09 && pSense[9] == 0x0C) {
            const unsigned error = pSense[11], status = pSense[21];
            if ((status & 0x21) == 0) {
                return CResult::Ok(); // neither ERR nor DF :)
            }
            return CResult::Fail(CText::Format(Tr("ATA command %02Xh failed: status=%02Xh, error=%02Xh", "ATA-команда %02Xh завершилась ошибкой: status=%02Xh, error=%02Xh"), m_command, status, error));
        }
    }
    else if (senseSize >= 14 && (format == 0x70 || format == 0x71)) { // fixed format (*_*)
        key = pSense[2] & 0x0F;
        asc = pSense[12];
        ascq = pSense[13];
    }

    const bool checkCondition = scsiStatus == 0x02 && format != 0;
    if (key <= 1 && (scsiStatus == 0 || checkCondition)) {
        return CResult::Ok() ;
    }
    return CResult::Fail(CText::Format(Tr("ATA command %02Xh rejected: SCSI status %02Xh, sense %X/%02X/%02X", "ATA-команда %02Xh отклонена: статус SCSI %02Xh, sense %X/%02X/%02X"), m_command, static_cast<unsigned>(scsiStatus), key, asc, ascq));
}
