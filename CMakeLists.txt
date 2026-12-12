cmake_minimum_required(VERSION 3.16)
project(ssd-flash-id VERSION 1.0.0 LANGUAGES C CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "Windows only (x86 and x64)")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_definitions(UNICODE _UNICODE)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_definitions(_WIN32_WINNT=0x0A00)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8> $<$<COMPILE_LANGUAGE:C,CXX>:/W4>)
else()
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:-Wall> $<$<COMPILE_LANGUAGE:C,CXX>:-Wextra>)
    add_link_options(-static $<$<CONFIG:Release>:-s>)
endif()

# --- core ---

add_library(core STATIC
    src/common/Buffer.cpp
    src/common/Text.cpp
    src/controller/Controller.cpp
    src/controller/ControllerList.cpp
    src/controller/nvme/Innogrit.cpp
    src/controller/nvme/Marvell.cpp
    src/controller/nvme/Maxio.cpp
    src/controller/nvme/Phison.cpp
    src/controller/nvme/Realtek.cpp
    src/controller/nvme/Smi.cpp
    src/controller/nvme/Tenafe.cpp
    src/controller/sata/JmSata.cpp
    src/controller/sata/RealtekSata.cpp
    src/controller/sata/SandForceSata.cpp
    src/controller/sata/SmiSata.cpp
    src/controller/sata/YeestorSata.cpp
    src/device/AtaDevice.cpp
    src/device/NvmeDevice.cpp
    src/identify/AtaIdentity.cpp
    src/identify/NvmeHealth.cpp
    src/identify/NvmeIdentity.cpp
    src/nand/NandDb.cpp
    src/pci/PciDb.cpp
    src/platform/DriveEnumerator.cpp
    src/platform/DriveInfo.cpp
    src/platform/Platform.cpp
    src/platform/WinAtaDevice.cpp
    src/platform/WinHandle.cpp
    src/platform/WinNvmeDevice.cpp
    src/platform/WinText.cpp
    src/report/Report.cpp
    src/scanner/Detector.cpp
    src/scanner/Scanner.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC setupapi cfgmgr32 shell32 advapi32)

# --- window ---

add_library(imgui STATIC
    utilities/imgui/imgui.cpp
    utilities/imgui/imgui_draw.cpp
    utilities/imgui/imgui_tables.cpp
    utilities/imgui/imgui_widgets.cpp
    utilities/imgui/backends/imgui_impl_dx11.cpp
    utilities/imgui/backends/imgui_impl_win32.cpp
)
target_include_directories(imgui PUBLIC utilities/imgui utilities/imgui/backends)
target_compile_definitions(imgui PUBLIC IMGUI_DISABLE_DEMO_WINDOWS IMGUI_DISABLE_DEBUG_TOOLS IMGUI_IMPL_WIN32_DISABLE_GAMEPAD)
target_link_libraries(imgui PUBLIC d3d11 dxgi dwmapi gdi32 imm32 user32)
if(MSVC)
    target_link_libraries(imgui PUBLIC d3dcompiler)
else()
    target_link_libraries(imgui PUBLIC d3dcompiler_47)
endif()

add_executable(ssd-flash-id-gui WIN32
    src/gui/App.cpp
    src/gui/Dropdown.cpp
    src/gui/Flag.cpp
    src/gui/Image.cpp
    src/gui/Main.cpp
    src/gui/Theme.cpp
    src/gui/Widgets.cpp
    src/gui/Window.cpp
    src/gui/pages/FlashPage.cpp
    src/gui/pages/InfoPage.cpp
    src/gui/pages/LogPage.cpp
    src/gui/pages/SmartPage.cpp
    src/gui/resources/app.rc
)
target_link_libraries(ssd-flash-id-gui PRIVATE core imgui dcomp windowscodecs comdlg32 ole32 uuid)
if(MSVC)
    target_link_options(ssd-flash-id-gui PRIVATE /MANIFEST:NO) # app.rc already has one
else()
    target_link_options(ssd-flash-id-gui PRIVATE -municode -Wl,--subsystem,windows) # zig ignores -mwindows
endif()
