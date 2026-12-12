#pragma once

#include "device/AtaDevice.h"
#include "device/NvmeDevice.h"
#include "nand/NandDb.h"

#include <string>
#include <vector>

enum class EFamily {
    Unknown,
    Smi,
    Realtek,
    Phison,
    Maxio,
    Marvell,
    Innogrit,
    Tenafe,
    JmSata,
    SmiSata,
    YeestorSata,
    SandForceSata,
    RealtekSata
};

enum class ERealtekVariant {
    V1, // RTS5762/63
    V2  // RTS5765/66/72
};

struct SFlashBank {
    uint32_t number = 0;
    FlashId id{};
    std::string position; // "CH0 CE1" if the protocol reports it
};

struct SFlashResult {
    std::string controller; // name reported by the controller, may be empty
    std::string method;     // command that returned the IDs
    std::vector<SFlashBank> banks;
};

struct SReadOptions {
    ERealtekVariant realtek = ERealtekVariant::V1;
};

class CController {
public:
    CController(EFamily family, const char* pTitle) : m_family(family), m_pTitle(pTitle) { }
    virtual ~CController() = default;

    EFamily Family() const {
        return m_family;
    }

    const char* Title() const { // "Silicon Motion"
        return m_pTitle;
    }

    virtual bool IsSata() const = 0;
    virtual bool IsReadOnly() const = 0; // may be tried on an unidentified drive

protected:
    static bool AddBank(SFlashResult& result, size_t number, const uint8_t* pId, size_t length = 8, std::string position = {}); // skips invalid IDs
    static void ScanBanks(SFlashResult& result, const CBuffer& buffer, size_t begin, size_t end, size_t step = 8);
    static void ScanLeadingBanks(SFlashResult& result, const CBuffer& buffer, size_t maxBanks); // stops at the first invalid ID
    CResult NoBanks() const;

private:
    EFamily m_family;
    const char* m_pTitle;
};

class CNvmeController : public CController {
public:
    using CController::CController;

    bool IsSata() const override {
        return false;
    }

    virtual std::vector<uint8_t> Opcodes() const = 0;
    virtual bool Probe(CNvmeDevice* pDevice) const; // read-only check that the controller may belong to this family
    virtual CResult ReadFlashId(CNvmeDevice* pDevice, const SReadOptions& options, SFlashResult& result) const = 0;

protected:
    static SNvmeCommand Command(uint8_t opcode, uint32_t cdw10, uint32_t cdw12 = 0, uint32_t cdw13 = 0, uint32_t cdw14 = 0, uint32_t cdw15 = 0);
};

class CSataController : public CController {
public:
    using CController::CController;

    bool IsSata() const override {
        return true;
    }

    virtual CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const = 0;

protected:
    static SAtaTaskfile Taskfile(uint8_t command, uint8_t features, uint8_t count, uint8_t lbaLow, uint8_t lbaMid, uint8_t lbaHigh, uint8_t device);
};
