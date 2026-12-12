#include "report/Report.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "controller/ControllerList.h"

std::vector<CPropertyGroup> CReport::Groups(const SDriveReport& report) const {
    std::vector<CPropertyGroup> groups = InfoGroups(report);
    for (CPropertyGroup& group : SmartGroups(report)) {
        groups.push_back(std::move(group));
    }
    return groups;
}

std::vector<CPropertyGroup> CReport::InfoGroups(const SDriveReport& report) const {
    std::vector<CPropertyGroup> groups;
    groups.push_back(DriveGroup(report));
    if (report.drive.bus == EBus::Nvme) {
        groups.push_back(ControllerGroup(report));
    }

    if (report.nvme) {
        CPropertyGroup group("NVMe");
        report.nvme->Describe(group);
        if (report.nvmeNamespace) {
            report.nvmeNamespace->Describe(group);
        }
        groups.push_back(std::move(group));
    }

    if (report.ata) {
        CPropertyGroup group("SATA");
        report.ata->Describe(group);
        groups.push_back(std::move(group));
    }
    return groups;
}

std::vector<CPropertyGroup> CReport::SmartGroups(const SDriveReport& report) const {
    std::vector<CPropertyGroup> groups;
    if (report.health) {
        CPropertyGroup group("SMART");
        report.health->Describe(group);
        groups.push_back(std::move(group));
    }

    if (report.smart) {
        CPropertyGroup group(Tr("SMART: raw (value / worst)", "SMART: сырое (текущее / худшее)"));
        report.smart->Describe(group);
        groups.push_back(std::move(group));
    }
    return groups;
}

CPropertyGroup CReport::DriveGroup(const SDriveReport& report) {
    CPropertyGroup group(Tr("Drive", "Диск"));
    group.Add(Tr("Model", "Модель"), report.drive.model);
    group.Add(Tr("Firmware", "Прошивка"), report.drive.firmware);
    group.Add(Tr("Serial number", "Серийный номер"), report.drive.serial);
    group.Add(Tr("Capacity", "Емкость"), report.drive.size ? CText::Size(report.drive.size) : "");
    group.Add(Tr("Bus", "Шина"), report.drive.BusName());
    group.Add(Tr("Volumes", "Тома"), report.drive.MountList());
    group.Add(Tr("Device", "Устройство"), report.drive.ShortName());
    return group;
}

CPropertyGroup CReport::ControllerGroup(const SDriveReport& report) {
    CPropertyGroup group(Tr("Controller", "Контроллер"));
    const SDetection& detection = report.detection;
    const CController* pController = pControllers->Find(detection.family);
    if (pController) {
        group.Add(Tr("Family", "Семейство"), pController->Title());
    }

    group.Add(Tr("Chip", "Чип"), detection.controller);
    group.Add(Tr("Detected by", "Определен по"), detection.source);
    group.Add(Tr("PCI database", "База PCI"), detection.pciName);
    if (!detection.pciName.empty()) {
        group.Add(Tr("DRAM cache", "DRAM-буфер"), detection.dramless ? Tr("none (DRAM-less)", "нет (DRAM-less)") : Tr("not marked as DRAM-less", "нет отметки DRAM-less"));
    }

    if (report.effects) {
        const std::string opcodes = report.effects->VendorOpcodes();
        group.Add(Tr("Vendor opcodes allowed by Windows", "Вендорские команды, разрешенные Windows"), opcodes.empty() ? Tr("none", "нет") : opcodes);
    }

    if (report.drive.pcie) {
        const SPcieInfo& pcie = *report.drive.pcie;
        group.Add("PCI ID", CText::Format("%04X:%04X", static_cast<unsigned>(pcie.vendor), static_cast<unsigned>(pcie.device)));
        group.Add("PCI Subsystem", CText::Format("%04X:%04X rev %02X", static_cast<unsigned>(pcie.subVendor), static_cast<unsigned>(pcie.subDevice), static_cast<unsigned>(pcie.revision)));
        if (pcie.currentGen != 0) {
            group.Add(Tr("PCIe link", "Линк PCIe"), CText::Format(Tr("Gen%d x%d (max Gen%d x%d)", "Gen%d x%d (макс. Gen%d x%d)"), pcie.currentGen, pcie.currentWidth, pcie.maxGen, pcie.maxWidth));
        }
        group.Add(Tr("Driver", "Драйвер"), pcie.driver);
    }
    return group;
}

std::string CReport::Header(const SDriveReport& report, const SFlashReport* pFlash) {
    std::string text = "Model      : " + report.drive.model + "\n";
    text += "Firmware   : " + report.drive.firmware + "\n";
    const CController* pController = pControllers->Find(report.detection.family);
    if (pFlash && pFlash->result) {
        text += CText::Format("Controller : %s (%s)\n", pFlash->controller.c_str(), pFlash->family.c_str());
    }
    else if (pController) {
        const std::string chip = report.detection.controller.empty() ? "?" : report.detection.controller;
        text += CText::Format("Controller : %s (%s)\n", chip.c_str(), pController->Title());
    }
    return text;
}

std::string CReport::Banks(const SFlashReport& flash) {
    std::string text;
    for (const SFlashBank& bank : flash.flash.banks) {
        const SFlashInfo info = pNandDb->Decode(bank.id);
        text += CText::Format("Bank%02u: %s - ", bank.number, CNandDb::ToString(bank.id).c_str()) + info.Description();
        if (info.dies > 0) {
            text += CText::Format(", %d %s/CE", info.dies, info.dies == 1 ? "die" : "dies");
        }
        if (info.densityGbit > 0) {
            text += ", " + info.Density() + "/CE";
        }
        if (!bank.position.empty()) {
            text += " [" + bank.position + "]";
        }
        text += "\n";
    }
    return text;
}

std::string CReport::Details(const SDriveReport& report) const {
    std::string text;
    for (const CPropertyGroup& group : Groups(report)) {
        text += "\n[" + group.Title() + "]\n";
        for (const SProperty& item : group.Items()) {
            text += "  " + item.name + ": " + item.value + "\n";
        }
    }
    return text;
}

std::string CReport::Text(const SDriveReport& report, const SFlashReport* pFlash) const {
    std::string text = Header(report, pFlash);
    if (pFlash) {
        text += "\n";
        text += pFlash->result ? Banks(*pFlash) : "Flash ID: " + pFlash->result.Error() + "\n";
    }

    if (!report.error.empty()) {
        text += "\n" + report.error + "\n";
    }
    return text + Details(report);
}

std::string CReport::Json(const SDriveReport& report, const SFlashReport* pFlash) const {
    const auto quote = [](const std::string& s) {
        return "\"" + CText::JsonEscape(s) + "\"";
    };

    std::string text = "{\n";
    text += "  \"device\": " + quote(report.drive.path) + ",\n";
    text += "  \"bus\": " + quote(report.drive.BusName()) + ",\n";
    text += "  \"model\": " + quote(report.drive.model) + ",\n";
    text += "  \"serial\": " + quote(report.drive.serial) + ",\n";
    text += "  \"firmware\": " + quote(report.drive.firmware) + ",\n";
    text += "  \"size\": " + std::to_string(report.drive.size) + ",\n";
    const bool readOk = pFlash && pFlash->result;
    text += "  \"controller\": " + quote(readOk ? pFlash->controller : report.detection.controller) + ",\n";
    if (pFlash && !pFlash->result) {
        text += "  \"flash_error\": " + quote(pFlash->result.Error()) + ",\n";
    }

    text += "  \"banks\": [";
    if (readOk) {
        bool first = true;
        for (const SFlashBank& bank : pFlash->flash.banks) {
            const SFlashInfo info = pNandDb->Decode(bank.id);
            text += first ? "\n" : ",\n";
            first = false;
            text += CText::Format("    {\"bank\": %u, \"id\": ", bank.number) + quote(CNandDb::ToString(bank.id));
            text += ", \"manufacturer\": " + quote(info.manufacturer) + ", \"tech\": " + quote(info.tech) + ", \"cell\": " + quote(info.cell);
            text += ", \"page\": " + quote(info.page) + CText::Format(", \"dies\": %d, \"density_gbit\": %d}", info.dies, info.densityGbit);
        }
        text += "\n  ";
    }

    text += "],\n  \"details\": {";
    bool firstGroup = true;
    for (const CPropertyGroup& group : Groups(report)) {
        text += firstGroup ? "\n" : ",\n";
        firstGroup = false;
        text += "    " + quote(group.Title()) + ": {";
        bool firstItem = true;
        for (const SProperty& item : group.Items()) {
            text += firstItem ? "\n" : ",\n";
            firstItem = false;
            text += "      " + quote(item.name) + ": " + quote(item.value);
        }
        text += "\n    }";
    }
    return text + "\n  }\n}\n";
}
