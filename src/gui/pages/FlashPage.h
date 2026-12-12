#pragma once

#include "gui/pages/Page.h"

class CFlashPage : public CPage { // decoded flash IDs
public:
    const char* Title() const override {
        return "Flash ID";
    }

    void Draw(const SDriveState& state) override;

private:
    static void DrawMessage(const char* pTitle, const std::string& text);
    static void DrawBanks(const SFlashReport& flash);
    static bool IsUniform(const SFlashReport& flash); // the same chip in every bank
};
