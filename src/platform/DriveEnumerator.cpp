#include "platform/DriveEnumerator.h"

#include "common/Buffer.h"
#include "common/Text.h"
#include "platform/WinText.h"

#include <cwchar>

#include <winioctl.h>
#include <setupapi.h>
#include <cfgmgr32.h>

namespace {
    const GUID kDiskInterface = {
        0x53f56307,
        0xb6bf,
        0x11d0,
        {0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b}
    }; // GUID_DEVINTERFACE_DISK
    const GUID kPciProperties = {
        0x3ab22e31,
        0x8264,
        0x4b4e,
        {0x9a, 0xf5, 0xa8, 0xd2, 0xd8, 0xe3, 0x3e, 0x62}
    }; // DEVPKEY_PciDevice_*
    const DEVPROPKEY kServiceProperty = {
        {
            0xa45c254e, 0xdf1c, 0x4efd,
            {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}
        },
        6
    };

    constexpr DWORD kCurrentLinkSpeed = 9;
    constexpr DWORD kCurrentLinkWidth = 10;
    constexpr DWORD kMaxLinkSpeed = 11;
    constexpr DWORD kMaxLinkWidth = 12;
}

std::vector<SDriveInfo> CDriveEnumerator::Enumerate() const {
    const HDEVINFO devices = SetupDiGetClassDevsW(&kDiskInterface, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devices == INVALID_HANDLE_VALUE) {
        return {};
    }

    const LetterMap letters = DriveLetters();
    std::map<DWORD, SDriveInfo> drives; // sorted by disk number
    SP_DEVICE_INTERFACE_DATA item = {};
    item.cbSize = sizeof item;
    for (DWORD index = 0; SetupDiEnumDeviceInterfaces(devices, nullptr, &kDiskInterface, index, &item); ++index) {
        DWORD size = 0;
        SetupDiGetDeviceInterfaceDetailW(devices, &item, nullptr, 0, &size, nullptr);
        if (size < sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)) {
            continue;
        }
        std::vector<uint64_t> storage((size + 7) / 8); // keeps the structure aligned
        auto* pDetail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(storage.data());
        pDetail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        SP_DEVINFO_DATA info = {};
        info.cbSize = sizeof info;
        if (!SetupDiGetDeviceInterfaceDetailW(devices, &item, pDetail, size, nullptr, &info)) {
            continue;
        }

        const CWinHandle handle(pDetail->DevicePath, 0);
        STORAGE_DEVICE_NUMBER number = {};
        if (!handle.IsValid() || !handle.Ioctl(IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0, &number, sizeof number)) {
            continue;
        }

        SDriveInfo drive;
        drive.path = CText::Format("\\\\.\\PhysicalDrive%lu", static_cast<unsigned long>(number.DeviceNumber));
        ReadDescriptor(handle, drive);
        if (drive.bus == EBus::Nvme) {
            drive.pcie = ReadPcie(info.DevInst);
        }
        const auto it = letters.find(number.DeviceNumber);
        if (it != letters.end()) {
            drive.mounts = it->second;
        }
        drives[number.DeviceNumber] = std::move(drive);
    }

    SetupDiDestroyDeviceInfoList(devices);

    std::vector<SDriveInfo> out;
    for (auto& entry : drives) {
        out.push_back(std::move(entry.second));
    }
    return out;
}

void CDriveEnumerator::ReadDescriptor(const CWinHandle& handle, SDriveInfo& drive) {
    DISK_GEOMETRY_EX geometry = {};
    if (handle.Ioctl(IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, nullptr, 0, &geometry, sizeof geometry)) {
        drive.size = static_cast<uint64_t>(geometry.DiskSize.QuadPart);
    }

    STORAGE_PROPERTY_QUERY query = {};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType = PropertyStandardQuery;
    CBuffer buffer(4096);
    if (!handle.Ioctl(IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof query, buffer.Data(), static_cast<DWORD>(buffer.Size()))) {
        return;
    }

    const auto text = [&buffer](DWORD offset) {
        size_t length = 0;
        while (offset != 0 && offset + length < buffer.Size() && buffer[offset + length] != 0) {
            ++length;
        }
        return buffer.Ascii(offset, length);
    };

    const auto* pDescriptor = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR*>(buffer.Data());
    drive.model = text(pDescriptor->ProductIdOffset);
    drive.firmware = text(pDescriptor->ProductRevisionOffset);
    drive.serial = text(pDescriptor->SerialNumberOffset);

    switch (static_cast<int>(pDescriptor->BusType)) {
        case 0x11: { // BusTypeNvme
            drive.bus = EBus::Nvme;
            drive.serial.clear(); // an EUI-64 here, the real one comes from Identify
            break;
        }
        case 0x03:   // BusTypeAta
        case 0x0B: { // BusTypeSata
            drive.bus = EBus::Sata;
            break;
        }
        case 0x07: { // BusTypeUsb
            drive.bus = EBus::Usb;
            break;
        }
        default: {
            break;
        }
    }
}

std::optional<SPcieInfo> CDriveEnumerator::ReadPcie(DWORD diskNode) {
    DEVINST controller = 0;
    wchar_t id[MAX_DEVICE_ID_LEN + 1] = {};
    if (CM_Get_Parent(&controller, diskNode, 0) != CR_SUCCESS || CM_Get_Device_IDW(controller, id, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) {
        return std::nullopt;
    }

    const std::wstring instance = id;
    if (instance.compare(0, 4, L"PCI\\") != 0) { // a virtual device when Intel VMD or RST is used
        return std::nullopt;
    }

    SPcieInfo info;
    const unsigned subsystem = HexAfter(instance, L"SUBSYS_", 8);
    info.vendor = static_cast<uint16_t>(HexAfter(instance, L"VEN_", 4));
    info.device = static_cast<uint16_t>(HexAfter(instance, L"DEV_", 4));
    info.subDevice = static_cast<uint16_t>(subsystem >> 16);
    info.subVendor = static_cast<uint16_t>(subsystem);
    info.revision = static_cast<uint8_t>(HexAfter(instance, L"REV_", 2));
    info.currentGen = PciProperty(controller, kCurrentLinkSpeed);
    info.currentWidth = PciProperty(controller, kCurrentLinkWidth);
    info.maxGen = PciProperty(controller, kMaxLinkSpeed);
    info.maxWidth = PciProperty(controller, kMaxLinkWidth);
    info.location = CWinText::ToUtf8(instance);

    wchar_t service[256] = {};
    ULONG size = sizeof service - sizeof(wchar_t);
    DEVPROPTYPE type = 0;
    if (CM_Get_DevNode_PropertyW(controller, &kServiceProperty, &type, reinterpret_cast<PBYTE>(service), &size, 0) == CR_SUCCESS) {
        info.driver = CWinText::ToUtf8(service);
    }
    return info;
}

int CDriveEnumerator::PciProperty(DWORD node, DWORD propertyId) {
    const DEVPROPKEY key = {kPciProperties, propertyId};
    DEVPROPTYPE type = 0;
    ULONG value = 0, size = sizeof value;
    if (CM_Get_DevNode_PropertyW(node, &key, &type, reinterpret_cast<PBYTE>(&value), &size, 0) != CR_SUCCESS || type != DEVPROP_TYPE_UINT32) {
        return 0;
    }
    return static_cast<int>(value);
}

unsigned CDriveEnumerator::HexAfter(const std::wstring& text, const wchar_t* pTag, size_t digits) {
    const size_t position = text.find(pTag);
    if (position == std::wstring::npos) {
        return 0;
    }
    return static_cast<unsigned>(std::wcstoul(text.substr(position + std::wcslen(pTag), digits).c_str(), nullptr, 16));
}

CDriveEnumerator::LetterMap CDriveEnumerator::DriveLetters() {
    LetterMap letters;
    const DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        if ((mask & (1u << i)) == 0) {
            continue;
        }
        const std::wstring letter = {static_cast<wchar_t>(L'A' + i), L':'};
        const UINT type = GetDriveTypeW((letter + L"\\").c_str());
        if (type != DRIVE_FIXED && type != DRIVE_REMOVABLE) {
            continue;
        }
        const CWinHandle handle((L"\\\\.\\" + letter).c_str(), 0);
        STORAGE_DEVICE_NUMBER number = {};
        if (handle.IsValid() && handle.Ioctl(IOCTL_STORAGE_GET_DEVICE_NUMBER, nullptr, 0, &number, sizeof number) && number.DeviceType == FILE_DEVICE_DISK) {
            letters[number.DeviceNumber].push_back(CWinText::ToUtf8(letter));
        }
    }
    return letters;
}
