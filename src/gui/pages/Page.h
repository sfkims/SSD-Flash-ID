#pragma once

#include "scanner/Scanner.h"

#include <optional>

struct SDriveState {
    SDriveReport report;
    std::optional<SFlashReport> flash; // empty until the first read
};

class CPage {
public:
    virtual ~CPage() = default;

    virtual const char* Title() const = 0;
    virtual void Draw(const SDriveState& state) = 0;
};
