#include "pci/PciDb.h"

namespace {
    const SPciDevice kDevices[] = {
        #include "pci/PciTable.inc"
    };
}

const SPciDevice* CPciDb::Find(uint16_t vendor, uint16_t device) const {
    for (const SPciDevice& row : kDevices) {
        if (row.vendor == vendor && row.device == device) {
            return &row;
        }
    }
    return nullptr;
}

EFamily CPciDb::FamilyByVendor(uint16_t vendor) const {
    switch (vendor) {
        case 0x126F: {
            return EFamily::Smi;
        }
        case 0x10EC: {
            return EFamily::Realtek;
        }
        case 0x1987: {
            return EFamily::Phison;
        }
        case 0x1E4B: {
            return EFamily::Maxio;
        }
        case 0x1DBE: {
            return EFamily::Innogrit;
        }
        case 0xFE19: {
            return EFamily::Tenafe;
        }
        default: { // 2646h is Kingston, its drives use many different controllers
            return EFamily::Unknown;
        }
    }
}
