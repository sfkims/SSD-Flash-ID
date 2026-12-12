#include "scanner/Scanner.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "controller/ControllerList.h"

#include <algorithm>

SDriveReport CScanner::Inspect(const SDriveInfo& drive) const {
    SDriveReport report;
    report.drive = drive;
    if (drive.bus == EBus::Nvme) {
        InspectNvme(report);
    }
    else if (drive.bus == EBus::Sata || drive.bus == EBus::Usb) {
        InspectAta(report);
    }
    else {
        report.error = Tr("this bus is not supported (RAID, VMD or a virtual disk)", "эта шина не поддерживается (RAID, VMD или виртуальный диск)");
    }
    return report;
}

void CScanner::InspectNvme(SDriveReport& report) {
    CResult opened = CResult::Ok();
    const std::unique_ptr<CNvmeDevice> pDevice = pPlatform->OpenNvme(report.drive.path, opened);
    if (!pDevice) {
        report.error = opened.Error();
        report.detection = pDetector->DetectNvme(report.drive, nullptr);
        return;
    }

    pDevice->SetTracer(&report.tracer);

    CBuffer controller(CNvmeIdentity::kSize);
    if (CResult r = pDevice->Identify(0x01, 0, controller); !r) {
        report.error = r.Error();
        report.detection = pDetector->DetectNvme(report.drive, nullptr);
        return;
    }

    report.nvme.emplace(std::move(controller));
    report.drive.model = report.nvme->Model();
    report.drive.serial = report.nvme->Serial();
    report.drive.firmware = report.nvme->Firmware();

    CBuffer space(CNvmeNamespace::kSize);
    if (pDevice->Identify(0x00, 1, space)) {
        report.nvmeNamespace.emplace(std::move(space));
        if (report.drive.size == 0) {
            report.drive.size = report.nvmeNamespace->SizeBytes();
        }
    }

    CBuffer health(CNvmeHealth::kSize);
    if (pDevice->LogPage(0x02, health)) {
        report.health.emplace(std::move(health));
    }

    CBuffer effects(CEffectsLog::kSize);
    if (pDevice->LogPage(0x05, effects) && !effects.IsBlank()) {
        report.effects.emplace(std::move(effects));
    }

    report.detection = pDetector->DetectNvme(report.drive, &*report.nvme);
}

void CScanner::InspectAta(SDriveReport& report) {
    CResult opened = CResult::Ok();
    const std::unique_ptr<CAtaDevice> pDevice = pPlatform->OpenAta(report.drive.path, report.drive.bus, opened);
    if (!pDevice) {
        report.error = opened.Error();
        return;
    }

    pDevice->SetTracer(&report.tracer);

    CBuffer identity(CAtaIdentity::kSize);
    if (CResult r = pDevice->Identify(identity); !r) {
        report.error = r.Error();
        return;
    }

    if (identity.IsBlank()) {
        report.error = Tr("the drive returned an empty IDENTIFY response", "диск вернул пустой ответ IDENTIFY");
        return;
    }

    report.ata.emplace(std::move(identity));
    report.drive.model = report.ata->Model();
    report.drive.serial = report.ata->Serial();
    report.drive.firmware = report.ata->Firmware();
    if (report.drive.size == 0) {
        report.drive.size = report.ata->SizeBytes();
    }

    report.detection = pDetector->DetectSata(*report.ata);

    CBuffer smart(CSmartTable::kSize);
    if (pDevice->SmartData(smart) && !smart.IsBlank()) {
        report.smart.emplace(std::move(smart));
    }
}

SHealthData CScanner::ReadHealth(const SDriveInfo& drive) const {
    SHealthData data;
    CResult opened = CResult::Ok();
    if (drive.bus == EBus::Nvme) {
        const std::unique_ptr<CNvmeDevice> pDevice = pPlatform->OpenNvme(drive.path, opened);
        CBuffer health(CNvmeHealth::kSize);
        if (pDevice && pDevice->LogPage(0x02, health)) {
            data.health.emplace(std::move(health));
        }
    }
    else if (drive.bus == EBus::Sata || drive.bus == EBus::Usb) {
        const std::unique_ptr<CAtaDevice> pDevice = pPlatform->OpenAta(drive.path, drive.bus, opened);
        CBuffer smart(CSmartTable::kSize);
        if (pDevice && pDevice->SmartData(smart) && !smart.IsBlank()) {
            data.smart.emplace(std::move(smart));
        }
    }
    return data;
}

SFlashReport CScanner::ReadFlash(const SDriveReport& report, EFamily chosen) const {
    SFlashReport out;
    if (!pPlatform->IsElevated()) {
        out.result = CResult::Fail(Tr("reading flash IDs requires administrator rights", "для чтения Flash ID нужны права администратора"));
    }
    else if (report.drive.bus == EBus::Nvme) {
        out.result = ReadNvme(report, chosen, out);
    }
    else if (report.drive.bus == EBus::Sata || report.drive.bus == EBus::Usb) {
        out.result = ReadSata(report, chosen, out);
    }
    else {
        out.result = CResult::Fail(report.error);
    }
    return out;
}

CResult CScanner::ReadNvme(const SDriveReport& report, EFamily chosen, SFlashReport& out) {
    CResult opened = CResult::Ok();
    const std::unique_ptr<CNvmeDevice> pDevice = pPlatform->OpenNvme(report.drive.path, opened);
    if (!pDevice) {
        return opened;
    }

    pDevice->SetTracer(&out.tracer);

    SReadOptions readOptions;
    readOptions.realtek = report.detection.realtek;

    const EFamily family = chosen != EFamily::Unknown ? chosen : report.detection.family;
    if (family != EFamily::Unknown) {
        const CNvmeController* pController = pControllers->FindNvme(family);
        if (!pController) {
            return CResult::Fail(Tr("this controller type is for SATA drives", "этот тип контроллера относится к SATA-дискам"));
        }
        SetController(pController, report, out);
        const CResult r = pController->ReadFlashId(pDevice.get(), readOptions, out.flash);
        if (r) {
            SetController(pController, report, out);
            return r;
        }
        const std::string blocked = BlockedOpcodes(pController, report);
        if (blocked.empty()) {
            return r;
        }
        return CResult::Fail(r.Error() + CText::Format(Tr(". The drive does not list command %s in its Command Effects Log, so the Windows driver blocks it", ". Диск не объявляет команду %s в Command Effects Log, поэтому драйвер Windows ее блокирует"), blocked.c_str()));
    }

    for (const auto& pController : pControllers->Nvme()) {
        if (!pController->IsReadOnly() && !pController->Probe(pDevice.get())) {
            continue;
        }
        SFlashResult flash;
        if (pController->ReadFlashId(pDevice.get(), readOptions, flash)) {
            out.flash = std::move(flash);
            SetController(pController.get(), report, out);
            return CResult::Ok();
        }
    }
    return CResult::Fail(Tr("the controller was not recognised; choose its type manually", "контроллер не распознан; выберите его тип вручную"));
}

CResult CScanner::ReadSata(const SDriveReport& report, EFamily chosen, SFlashReport& out) {
    if (!report.ata) {
        return CResult::Fail(report.error);
    }

    if (report.ata->IsHardDisk()) {
        return CResult::Fail(Tr("this is a hard disk, it has no NAND flash", "это жесткий диск, NAND-памяти в нем нет"));
    }

    CResult opened = CResult::Ok();
    const std::unique_ptr<CAtaDevice> pDevice = pPlatform->OpenAta(report.drive.path, report.drive.bus, opened);
    if (!pDevice) {
        return opened;
    }

    pDevice->SetTracer(&out.tracer);

    const EFamily family = chosen != EFamily::Unknown ? chosen : report.detection.family;
    if (family != EFamily::Unknown) {
        const CSataController* pController = pControllers->FindSata(family);
        if (!pController) {
            return CResult::Fail(Tr("this controller type is for NVMe drives", "этот тип контроллера относится к NVMe-дискам"));
        }
        const CResult r = pController->ReadFlashId(pDevice.get(), out.flash);
        SetController(pController, report, out);
        return r;
    }

    for (const auto& pController : pControllers->Sata()) {
        if (!pController->IsReadOnly()) {
            continue;
        }
        SFlashResult flash;
        if (pController->ReadFlashId(pDevice.get(), flash)) {
            out.flash = std::move(flash);
            SetController(pController.get(), report, out);
            return CResult::Ok();
        }
    }

    if (ReadEmbeddedId(report, out)) {
        return CResult::Ok();
    }

    return CResult::Fail(Tr("the controller was not recognised; choose its type manually", "контроллер не распознан; выберите его тип вручную"));
}

CResult CScanner::ReadEmbeddedId(const SDriveReport& report, SFlashReport& out) {
    constexpr size_t kOffset = 0x127; // Yeestor and SiliconGo keep the first bank's ID here
    const uint8_t* pId = report.ata->Data().At(kOffset);
    if (!pNandDb->IsValidId(pId, 8)) {
        return CResult::Fail({});
    }

    SFlashBank bank;
    std::copy(pId, pId + bank.id.size(), bank.id.begin());
    out.flash.banks.push_back(bank);
    out.flash.method = "ATA IDENTIFY DEVICE";
    out.controller = "SATA";
    return CResult::Ok();
}

void CScanner::SetController(const CController* pController, const SDriveReport& report, SFlashReport& out) {
    out.family = pController->Title();
    out.controller = out.flash.controller;
    if (out.controller.empty() && report.detection.family == pController->Family()) {
        out.controller = report.detection.controller;
    }

    if (out.controller.empty()) {
        out.controller = pController->Title();
    }
}

std::string CScanner::BlockedOpcodes(const CNvmeController* pController, const SDriveReport& report) {
    std::string text;
    if (!report.effects) {
        return text;
    }

    for (const uint8_t opcode : pController->Opcodes()) {
        if (!report.effects->Supports(opcode)) {
            text += CText::Format("%s%02Xh", text.empty() ? "" : ", ", static_cast<unsigned>(opcode));
        }
    }
    return text;
}
