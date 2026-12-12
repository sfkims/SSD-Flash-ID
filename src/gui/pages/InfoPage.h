#pragma once

#include "common/Lang.h"
#include "gui/pages/Page.h"

class CInfoPage : public CPage { // drive, controller and Identify data
public:
    const char* Title() const override {
        return Tr("Information", "Информация");
    }

    void Draw(const SDriveState& state) override;
};
