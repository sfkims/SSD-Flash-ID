#include "gui/pages/InfoPage.h"

#include "gui/Theme.h"
#include "gui/Widgets.h"
#include "report/Report.h"

void CInfoPage::Draw(const SDriveState& state) {
    if (!state.report.error.empty()) {
        CWidgets::Wrapped(state.report.error, CTheme::kError);
        CWidgets::Gap(16.0f);
    }

    for (const CPropertyGroup& group : pReport->InfoGroups(state.report)) {
        CWidgets::Properties(group);
    }
}
