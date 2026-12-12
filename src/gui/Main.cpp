#include "common/Lang.h"
#include "gui/App.h"

#include <objbase.h>

#include <cwchar>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR pArguments, int) {
    pLang->Set(std::wcsstr(pArguments, L"--lang=en") ? ELang::English : ELang::Russian);
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
        return 1;
    }

    {
        CWindow window;
        if (!window.Create(L"SSD Flash ID", CApp::kWidth, CApp::kHeight)) {
            MessageBoxW(nullptr, L"Could not create a Direct3D 11 window.", L"SSD Flash ID", MB_ICONERROR);
            return 1;
        }

        CApp app(&window);
        window.Run([&app] {
            app.Draw();
        });
    }

    CoUninitialize();
    return 0;
}
