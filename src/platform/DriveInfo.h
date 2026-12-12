#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

enum class EBus {
    Nvme,
    Sata,
    Usb,
    Other
};

struct SPcieInfo {
    uint16_t vendor = 0, device = 0, subVendor = 0, subDevice = 0;
    uint8_t revision = 0;
    int currentGen = 0, currentWidth = 0, maxGen = 0, maxWidth = 0; // 0 = unknown
    std::string driver;
    std::string location;
};

struct SDriveInfo {
    std::string path; // "\\.\PhysicalDrive0"
    EBus bus = EBus::Other;
    std::string model, serial, firmware;
    uint64_t size = 0;
    std::vector<std::string> mounts; // "C:"
    std::optional<SPcieInfo> pcie;

    const char* BusName() const;
    std::string MountList() const; // "C:, D:"
    std::string ShortName() const; // "PhysicalDrive0"
};
