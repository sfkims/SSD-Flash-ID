#pragma once

#include "identify/NvmeHealth.h"
#include "scanner/Detector.h"

#include <memory>
#include <optional>

struct SDriveReport {
    SDriveInfo drive;
    std::optional<CNvmeIdentity> nvme;
    std::optional<CNvmeNamespace> nvmeNamespace;
    std::optional<CNvmeHealth> health;
    std::optional<CEffectsLog> effects;
    std::optional<CAtaIdentity> ata;
    std::optional<CSmartTable> smart;
    SDetection detection;
    std::string error; // why the standard data is missing
    CTracer tracer;
};


struct SFlashReport {
    CResult result = CResult::Ok();
    std::string controller;
    std::string family;
    SFlashResult flash;
    CTracer tracer;
};

struct SHealthData { // what changes while the drive is working
    std::optional<CNvmeHealth> health;
    std::optional<CSmartTable> smart;
};

class CScanner {
public:
    SDriveReport Inspect(const SDriveInfo& drive) const;
    SHealthData ReadHealth(const SDriveInfo& drive) const; // one quick command
    SFlashReport ReadFlash(const SDriveReport& report, EFamily chosen) const; // Unknown = detect

private:
    static void InspectNvme(SDriveReport& report);
    static void InspectAta(SDriveReport& report);

    static CResult ReadNvme(const SDriveReport& report, EFamily chosen, SFlashReport& out);
    static CResult ReadSata(const SDriveReport& report, EFamily chosen, SFlashReport& out);
    static CResult ReadEmbeddedId(const SDriveReport& report, SFlashReport& out);

    static void SetController(const CController* pController, const SDriveReport& report, SFlashReport& out);
    static std::string BlockedOpcodes(const CNvmeController* pController, const SDriveReport& report);
};

inline const std::unique_ptr<CScanner> pScanner = std::make_unique<CScanner>();
