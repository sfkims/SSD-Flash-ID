#pragma once

#include "controller/Controller.h"

class CSandForceSata : public CSataController {
public:
    CSandForceSata() : CSataController(EFamily::SandForceSata, "SandForce") { }

    bool IsReadOnly() const override {
        return false;
    }

    CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const override;
};
