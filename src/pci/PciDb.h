#pragma once

#include "controller/Controller.h"

#include <cstdint>
#include <memory>

struct SPciDevice {
    uint16_t vendor, device;
    EFamily family;
    bool dramless;
    const char* controller; // "SM2267XT" or ""
    const char* name;       // "NV2 NVMe SSD [SM2267XT]"
};

class CPciDb {
public:
    const SPciDevice* Find(uint16_t vendor, uint16_t device) const; // nullptr if not listed
    EFamily FamilyByVendor(uint16_t vendor) const;                  // only for vendor IDs of controller makers
};

inline const std::unique_ptr<CPciDb> pPciDb = std::make_unique<CPciDb>();
