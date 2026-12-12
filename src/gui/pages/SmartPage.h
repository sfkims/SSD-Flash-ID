#pragma once

#include "gui/pages/Page.h"

class CSmartPage : public CPage { // NVMe health log or ATA attributes
public:
    const char* Title() const override {
        return "SMART";
    }

    void Draw(const SDriveState& state) override;
};
