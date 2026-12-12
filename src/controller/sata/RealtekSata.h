#pragma once

#include "controller/Controller.h"

class CRealtekSata : public CSataController {
public:
    CRealtekSata() : CSataController(EFamily::RealtekSata, "Realtek") { }

    bool IsReadOnly() const override { // needs an unlock command
        return false;
    }

    CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const override;
};
