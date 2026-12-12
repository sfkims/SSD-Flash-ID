#include "gui/pages/SmartPage.h"

#include "common/Lang.h"
#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "report/Report.h"

void CSmartPage::Draw(const SDriveState& state) {
    const std::vector<CPropertyGroup> groups = pReport->SmartGroups(state.report);
    if (groups.empty()) {
        CWidgets::Wrapped(Tr("The drive did not return SMART data.", "Диск не отдал данные SMART."), CTheme::kMuted);
        return;
    }

    for (const CPropertyGroup& group : groups) {
        CWidgets::Properties(group);
    }
}
