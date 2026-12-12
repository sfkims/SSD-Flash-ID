#pragma once

#include "controller/Controller.h"

#include <memory>

class CControllerList {
public:
    CControllerList();

    const CController* Find(EFamily family) const; // nullptr for Unknown
    const CNvmeController* FindNvme(EFamily family) const;
    const CSataController* FindSata(EFamily family) const;

    const std::vector<std::unique_ptr<CNvmeController>>& Nvme() const { // in probing
        return m_nvme;
    }

    const std::vector<std::unique_ptr<CSataController>>& Sata() const { // in probing
        return m_sata;
    }

private:
    std::vector<std::unique_ptr<CNvmeController>> m_nvme;
    std::vector<std::unique_ptr<CSataController>> m_sata;
};

inline const std::unique_ptr<CControllerList> pControllers = std::make_unique<CControllerList>();
