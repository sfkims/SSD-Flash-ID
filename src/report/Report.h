#pragma once

#include "common/Property.h"
#include "scanner/Scanner.h"

#include <memory>

class CReport {
public:
    std::vector<CPropertyGroup> InfoGroups(const SDriveReport& report) const;
    std::vector<CPropertyGroup> SmartGroups(const SDriveReport& report) const;

    std::string Text(const SDriveReport& report, const SFlashReport* pFlash) const;
    std::string Json(const SDriveReport& report, const SFlashReport* pFlash) const;

private:
    std::vector<CPropertyGroup> Groups(const SDriveReport& report) const; // both lists above
    static CPropertyGroup DriveGroup(const SDriveReport& report);
    static CPropertyGroup ControllerGroup(const SDriveReport& report);

    static std::string Header(const SDriveReport& report, const SFlashReport* pFlash);
    static std::string Banks(const SFlashReport& flash);
    std::string Details(const SDriveReport& report) const;
};

inline const std::unique_ptr<CReport> pReport = std::make_unique<CReport>();
