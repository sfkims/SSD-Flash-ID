#include "controller/Controller.h"

#include "common/Lang.h"
#include "common/Text.h"

#include <algorithm>

bool CController::AddBank(SFlashResult& result, size_t number, const uint8_t* pId, size_t length, std::string position) {
    if (!pNandDb->IsValidId(pId, length)) {
        return false;
    }

    SFlashBank bank;
    bank.number = static_cast<uint32_t>(number);
    bank.position = std::move(position);
    std::copy(pId, pId + std::min(length, bank.id.size()), bank.id.begin());
    result.banks.push_back(std::move(bank));
    return true;
}

void CController::ScanBanks(SFlashResult& result, const CBuffer& buffer, size_t begin, size_t end, size_t step) {
    const size_t limit = std::min(end, buffer.Size());
    for (size_t offset = begin, number = 0; offset + step <= limit; offset += step, ++number) {
        AddBank(result, number, buffer.At(offset), step);
    }
}

void CController::ScanLeadingBanks(SFlashResult& result, const CBuffer& buffer, size_t maxBanks) {
    for (size_t number = 0; number < maxBanks && (number + 1) * 8 <= buffer.Size(); ++number) {
        if (!AddBank(result, number, buffer.At(number * 8))) {
            break;
        }
    }
}

CResult CController::NoBanks() const {
    return CResult::Fail(CText::Format(Tr("%s: the drive answered, but the response has no valid flash IDs", "%s: диск ответил, но корректных Flash ID в ответе нет"), Title()));
}

bool CNvmeController::Probe(CNvmeDevice*) const {
    return IsReadOnly();
}

SNvmeCommand CNvmeController::Command(uint8_t opcode, uint32_t cdw10, uint32_t cdw12, uint32_t cdw13, uint32_t cdw14, uint32_t cdw15) {
    SNvmeCommand command;
    command.opcode = opcode;
    command.cdw10 = cdw10;
    command.cdw12 = cdw12;
    command.cdw13 = cdw13;
    command.cdw14 = cdw14;
    command.cdw15 = cdw15;
    return command;
}

SAtaTaskfile CSataController::Taskfile(uint8_t command, uint8_t features, uint8_t count, uint8_t lbaLow, uint8_t lbaMid, uint8_t lbaHigh, uint8_t device) {
    SAtaTaskfile taskfile;
    taskfile.command = command;
    taskfile.features = features;
    taskfile.count = count;
    taskfile.lbaLow = lbaLow;
    taskfile.lbaMid = lbaMid;
    taskfile.lbaHigh = lbaHigh;
    taskfile.device = device;
    return taskfile;
}
