#pragma once

#include "common/Lang.h"
#include "gui/pages/Page.h"

class CLogPage : public CPage { // every command sent to the drive
public:
    const char* Title() const override {
        return Tr("Log", "Журнал");
    }

    void Draw(const SDriveState& state) override;

private:
    static std::string Text(const SDriveState& state);
};
