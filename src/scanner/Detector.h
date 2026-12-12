#pragma once

#include "controller/Controller.h"
#include "identify/AtaIdentity.h"
#include "identify/NvmeIdentity.h"
#include "platform/Platform.h"

#include <memory>

struct SDetection {
    EFamily family = EFamily::Unknown;
    std::string controller; // "SM2267XT"
    std::string source;     // how it was found
    std::string pciName;    // "NV2 NVMe SSD [SM2267XT]"
    ERealtekVariant realtek = ERealtekVariant::V1;
    bool dramless = false;
};

class CDetector {
public:
    SDetection DetectNvme(const SDriveInfo& drive, const CNvmeIdentity* pIdentity) const;
    SDetection DetectSata(const CAtaIdentity& identity) const;

private:
    static bool DetectByFirmware(const std::string& firmware, SDetection& detection);
    static bool DetectByPci(const SPcieInfo& pcie, SDetection& detection);
    static bool DetectByModel(const std::string& model, SDetection& detection);
    static bool DetectByVendor(uint16_t vendor, SDetection& detection);
};

inline const std::unique_ptr<CDetector> pDetector = std::make_unique<CDetector>();
