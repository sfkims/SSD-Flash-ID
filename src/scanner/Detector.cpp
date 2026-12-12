#include "scanner/Detector.h"

#include "common/Lang.h"
#include "common/Text.h"
#include "controller/ControllerList.h"
#include "pci/PciDb.h"

namespace {
    struct SFirmwarePrefix {
        const char* prefix;
        const char* controller;
        EFamily family;
        ERealtekVariant realtek;
    };

    const SFirmwarePrefix kNvmeFirmware[] = {
        {"REALTEK_RL6447", "RTS5762/63", EFamily::Realtek, ERealtekVariant::V1},
        {"REALTEK_RL6577", "RTS5765/66", EFamily::Realtek, ERealtekVariant::V2},
        {"REALTEK_RL6817", "RTS5772", EFamily::Realtek, ERealtekVariant::V2},
        {"2260ROM:", "SM2260", EFamily::Smi, ERealtekVariant::V1},
        {"2262ROM:", "SM2262", EFamily::Smi, ERealtekVariant::V1},
        {"2262B", "SM2262EN", EFamily::Smi, ERealtekVariant::V1},
        {"2263ROM:", "SM2263EN", EFamily::Smi, ERealtekVariant::V1},
        {"2264", "SM2264", EFamily::Smi, ERealtekVariant::V1},
        {"2265", "SM2265", EFamily::Smi, ERealtekVariant::V1},
        {"2267", "SM2267", EFamily::Smi, ERealtekVariant::V1},
        {"2268", "SM2268", EFamily::Smi, ERealtekVariant::V1},
        {"2269", "SM2269", EFamily::Smi, ERealtekVariant::V1},
        {"2270", "SM2270", EFamily::Smi, ERealtekVariant::V1},
        {"2508", "SM2508", EFamily::Smi, ERealtekVariant::V1},
        {"8366", "SM8366", EFamily::Smi, ERealtekVariant::V1}
    };

    const SFirmwarePrefix kSataFirmware[] = {
        {"SM2246AA-", "SM2246EN/XT", EFamily::SmiSata, ERealtekVariant::V1},
        {"SM2256AB-", "SM2256/S", EFamily::SmiSata, ERealtekVariant::V1},
        {"SM2258AB-", "SM2258/XT", EFamily::SmiSata, ERealtekVariant::V1},
        {"SM2259AB-", "SM2259/XT", EFamily::SmiSata, ERealtekVariant::V1},
        {"SM2259AC-", "SM2259XT2", EFamily::SmiSata, ERealtekVariant::V1},
        {"REALTEK_RL6468", "RTS5732", EFamily::RealtekSata, ERealtekVariant::V1},
        {"REALTEK_RL6531", "RTS5733", EFamily::RealtekSata, ERealtekVariant::V1},
        {"REALTEK_RL6643", "RTS5735", EFamily::RealtekSata, ERealtekVariant::V1}
    };

    template <size_t N> bool MatchFirmware(const SFirmwarePrefix (&table)[N], const std::string& firmware, SDetection& detection) {
        for (const SFirmwarePrefix& row : table) {
            if (CText::StartsWith(firmware, row.prefix)) {
                detection.family = row.family;
                detection.controller = row.controller;
                detection.realtek = row.realtek;
                detection.source = Tr("firmware name", "имя прошивки");
                return true;
            }
        }
        return false;
    }
}

SDetection CDetector::DetectNvme(const SDriveInfo& drive, const CNvmeIdentity* pIdentity) const {
    SDetection detection;
    const std::string model = pIdentity ? pIdentity->Model() : drive.model;
    const std::string firmware = pIdentity ? pIdentity->Firmware() : drive.firmware;

    const bool foundByPci = drive.pcie && DetectByPci(*drive.pcie, detection);
    if (DetectByFirmware(firmware, detection) || foundByPci || DetectByModel(model, detection)) {
        return detection;
    }

    if (drive.pcie && (DetectByVendor(drive.pcie->vendor, detection) || DetectByVendor(drive.pcie->subVendor, detection))) {
        return detection;
    }

    if (pIdentity && !DetectByVendor(pIdentity->Vendor(), detection)) {
        DetectByVendor(pIdentity->SubVendor(), detection);
    }
    return detection;
}

SDetection CDetector::DetectSata(const CAtaIdentity& identity) const {
    SDetection detection;
    MatchFirmware(kSataFirmware, identity.Firmware(), detection);
    return detection;
}

bool CDetector::DetectByFirmware(const std::string& firmware, SDetection& detection) {
    return MatchFirmware(kNvmeFirmware, firmware, detection);
}

bool CDetector::DetectByPci(const SPcieInfo& pcie, SDetection& detection) {
    const SPciDevice* pDevice = pPciDb->Find(pcie.vendor, pcie.device);
    if (!pDevice) {
        return false;
    }

    detection.pciName = pDevice->name;
    detection.dramless = pDevice->dramless;
    if (pDevice->family == EFamily::Unknown) {
        return false;
    }

    detection.family = pDevice->family;
    detection.controller = pDevice->controller;
    detection.source = "PCI ID";
    const bool firstGeneration = detection.controller == "RTS5762" || CText::StartsWith(detection.controller, "RTS5763");
    detection.realtek = firstGeneration ? ERealtekVariant::V1 : ERealtekVariant::V2;
    return true;
}

bool CDetector::DetectByModel(const std::string& model, SDetection& detection) {
    if (model == "Merak Nvme Ssd Controller") {
        detection.family = EFamily::Tenafe;
    }
    else if (CText::Contains(model, "SM22") || CText::Contains(model, "SM25") || CText::Contains(model, "SM83")) {
        detection.family = EFamily::Smi;
    }
    else {
        return false;
    }

    detection.source = Tr("model name", "имя модели");
    return true;
}

bool CDetector::DetectByVendor(uint16_t vendor, SDetection& detection) {
    const EFamily family = pPciDb->FamilyByVendor(vendor);
    if (family == EFamily::Unknown) {
        return false;
    }

    detection.family = family;
    detection.source = "PCI Vendor ID";
    return true;
}
