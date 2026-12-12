#pragma once

#include "controller/Controller.h"

class CSmiSata : public CSataController {
public:
    CSmiSata() : CSataController(EFamily::SmiSata, "Silicon Motion") { }

    bool IsReadOnly() const override {
        return true;
    }

    CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const override;
};
