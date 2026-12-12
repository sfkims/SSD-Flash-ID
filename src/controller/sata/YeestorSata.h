#pragma once

#include "controller/Controller.h"

class CYeestorSata : public CSataController {
public:
    CYeestorSata() : CSataController(EFamily::YeestorSata, "Yeestor/SiliconGo") { }

    bool IsReadOnly() const override {
        return true;
    }

    CResult ReadFlashId(CAtaDevice* pDevice, SFlashResult& result) const override;
};
