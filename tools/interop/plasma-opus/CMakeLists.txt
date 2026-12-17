# Builds Plasma Opus's own theme profile and keymap code into a small command
# line tool, so that Plasma Impresario's exchange files can be checked against
# the real reader and writer instead of a copy of their rules.
#
#   git -C ../plasma-opus archive origin/main src/core | tar -x -C OPUS_SRC
#   cmake -S tools/interop/plasma-opus -B BUILD -DOPUS_SOURCE_DIR=OPUS_SRC
#
# Nothing of Plasma Opus is vendored here; OPUS_SOURCE_DIR must point at a
# checkout or archive holding its src/core directory.
cmake_minimum_required(VERSION 3.22)
project(plasma-opus-interop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

set(OPUS_SOURCE_DIR "" CACHE PATH "Plasma Opus source tree holding src/core")
set(core "${OPUS_SOURCE_DIR}/src/core")
if(NOT EXISTS "${core}/themeprofiles.cpp" OR NOT EXISTS "${core}/keymapfile.cpp")
    message(FATAL_ERROR "OPUS_SOURCE_DIR must hold Plasma Opus's src/core, got '${OPUS_SOURCE_DIR}'")
endif()

find_package(ECM REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
find_package(Qt6 REQUIRED COMPONENTS Core Gui)
find_package(KF6 REQUIRED COMPONENTS Config ConfigWidgets ColorScheme CoreAddons FileMetaData I18n KIO)
include(KDECompilerSettings NO_POLICY_SCOPE)

add_executable(plasma-opus-interop
    main.cpp
    ${core}/appfonts.cpp
    ${core}/appidentity.cpp
    ${core}/colorschemes.cpp
    ${core}/effectiveappearance.cpp
    ${core}/foldercolorrules.cpp
    ${core}/ignorelist.cpp
    ${core}/keybindings.cpp
    ${core}/keymapfile.cpp
    ${core}/navigationshortcuts.cpp
    ${core}/stylesheets.cpp
    ${core}/themeprofiles.cpp
)
kconfig_add_kcfg_files(plasma-opus-interop GENERATE_MOC ${core}/settings.kcfgc)
target_include_directories(plasma-opus-interop PRIVATE ${core} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(plasma-opus-interop PRIVATE
    Qt6::Core Qt6::Gui
    KF6::ConfigCore KF6::ConfigGui KF6::ColorScheme KF6::CoreAddons KF6::FileMetaData KF6::I18n KF6::KIOCore KF6::KIOGui
)
