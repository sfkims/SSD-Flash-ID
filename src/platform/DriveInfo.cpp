#include "platform/DriveInfo.h"

const char* SDriveInfo::BusName() const {
    switch (bus) {
        case EBus::Nvme: {
            return "NVMe";
        }
        case EBus::Sata: {
            return "SATA";
        }
        case EBus::Usb: {
            return "USB";
        }
        case EBus::Other: {
            break;
        }
    }
    return "?";
}

std::string SDriveInfo::MountList() const {
    std::string out;
    for (const std::string& mount : mounts) {
        out += (out.empty() ? "" : ", ") + mount;
    }
    return out;
}

std::string SDriveInfo::ShortName() const {
    const size_t slash = path.find_last_of('\\');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}
