#include "controller/ControllerList.h"

#include "controller/nvme/Innogrit.h"
#include "controller/nvme/Marvell.h"
#include "controller/nvme/Maxio.h"
#include "controller/nvme/Phison.h"
#include "controller/nvme/Realtek.h"
#include "controller/nvme/Smi.h"
#include "controller/nvme/Tenafe.h"
#include "controller/sata/JmSata.h"
#include "controller/sata/RealtekSata.h"
#include "controller/sata/SandForceSata.h"
#include "controller/sata/SmiSata.h"
#include "controller/sata/YeestorSata.h"

CControllerList::CControllerList() {
    m_nvme.push_back(std::make_unique<CPhison>()); // protocols with a signature check go first
    m_nvme.push_back(std::make_unique<CMaxio>());
    m_nvme.push_back(std::make_unique<CMarvell>());
    m_nvme.push_back(std::make_unique<CSmi>());
    m_nvme.push_back(std::make_unique<CInnogrit>());
    m_nvme.push_back(std::make_unique<CRealtek>());
    m_nvme.push_back(std::make_unique<CTenafe>());

    m_sata.push_back(std::make_unique<CYeestorSata>()); // from the least to the most invasive
    m_sata.push_back(std::make_unique<CSmiSata>());
    m_sata.push_back(std::make_unique<CSandForceSata>());
    m_sata.push_back(std::make_unique<CJmSata>());
    m_sata.push_back(std::make_unique<CRealtekSata>());
}

const CController* CControllerList::Find(EFamily family) const {
    if (const CController* pController = FindNvme(family)) {
        return pController;
    }
    return FindSata(family);
}

const CNvmeController* CControllerList::FindNvme(EFamily family) const {
    for (const auto& pController : m_nvme) {
        if (pController->Family() == family) {
            return pController.get();
        }
    }
    return nullptr;
}

const CSataController* CControllerList::FindSata(EFamily family) const {
    for (const auto& pController : m_sata) {
        if (pController->Family() == family) {
            return pController.get();
        }
    }
    return nullptr;
}
