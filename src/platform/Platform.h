#pragma once

#include "device/AtaDevice.h"
#include "device/NvmeDevice.h"
#include "platform/DriveInfo.h"

#include <memory>

class CPlatform {
public:
    std::vector<SDriveInfo> EnumerateDrives() const;

    std::unique_ptr<CNvmeDevice> OpenNvme(const std::string& path, CResult& result) const;
    std::unique_ptr<CAtaDevice> OpenAta(const std::string& path, EBus bus, CResult& result) const;

    bool IsElevated() const;
    CResult RestartElevated(const std::string& arguments) const; // shows the UAC prompt
};

inline const std::unique_ptr<CPlatform> pPlatform = std::make_unique<CPlatform>();
