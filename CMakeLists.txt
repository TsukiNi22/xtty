#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  CMakeLists.txt
#
#File Description:
#**  Build of xtty: core, terminal and graphical interfaces, packages
#**************************************************************#
cmake_minimum_required(VERSION 3.20)
set(TARGET xtty)
if(NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER clang++)
endif()
project(${TARGET} VERSION 0.6.0 LANGUAGES CXX)
if(WIN32)
    enable_language(RC)
endif()

# =========================
# Options
# =========================
option(XTTY_STABLE_RELEASE "Channel as stable release" OFF)
option(XTTY_GUI "Graphical interface (Qt 6), built when x::ui is there" ON)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compiler & standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination

# =========================
# Requirements
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED)
set(X_COMPONENTS app term design security net web)
if(BUILD_TESTS)
    list(APPEND X_COMPONENTS testkit testkit_term) # fakes of the tests
endif()
set(X_OPTIONAL)
if(XTTY_GUI)
    set(X_OPTIONAL ui)
endif()
find_package(libx 0.6 CONFIG REQUIRED COMPONENTS ${X_COMPONENTS} OPTIONAL_COMPONENTS ${X_OPTIONAL})

find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC_CORE
    ## Hosts
    src/xtty/core/host/Host.cpp
    src/xtty/core/host/HostStore.cpp
    src/xtty/core/host/ssh_config.cpp
    src/xtty/core/host/keys.cpp
    src/xtty/core/host/status.cpp

    ## SSH and forwards
    src/xtty/core/ssh/command.cpp
    src/xtty/core/transfer/forward.cpp
    src/xtty/core/transfer/sftp.cpp
    src/xtty/core/transfer/Browser.cpp
    src/xtty/core/snippet/Snippet.cpp
    src/xtty/core/snippet/broadcast.cpp

    ## Sessions and panes
    src/xtty/core/layout/Layout.cpp
    src/xtty/core/layout/Workspace.cpp
    src/xtty/core/session/launch.cpp
    src/xtty/core/session/Panes.cpp
    src/xtty/core/session/history.cpp
    src/xtty/core/session/record.cpp

    ## Direct mode and notifications
    src/xtty/core/direct/DirectLink.cpp
    src/xtty/core/direct/DirectServer.cpp
    src/xtty/core/notify/NoticeReader.cpp

    ## Daemon and durable sessions
    src/xtty/core/session/protocol.cpp
    src/xtty/core/session/Hub.cpp
    src/xtty/core/session/Daemon.cpp
    src/xtty/core/session/link.cpp
    src/xtty/core/session/DaemonPty.cpp
    src/xtty/core/session/reports.cpp
    src/xtty/core/session/share.cpp
    src/xtty/core/session/audit.cpp
    src/xtty/core/session/viewers.cpp
    src/xtty/core/session/predict.cpp

    ## Vault
    src/xtty/core/vault/Vault.cpp

    ## Application
    src/xtty/core/settings/Settings.cpp
    src/xtty/core/context/Context.cpp
    src/xtty/core/texts/texts.cpp
)

## Platform: the local socket, the process of the daemon, the raw terminal
if(WIN32)
    set(XTTY_PLATFORM windows)
else()
    set(XTTY_PLATFORM linux)
endif()
list(APPEND SRC_CORE
    src/xtty/platform/${XTTY_PLATFORM}/local_socket.cpp
    src/xtty/platform/${XTTY_PLATFORM}/process.cpp
    src/xtty/platform/${XTTY_PLATFORM}/console.cpp
)

set(SRC_FRONT
    ## Terminal interface
    src/xtty/ui/tty/pane_view.cpp
    src/xtty/ui/tty/HostPicker.cpp
    src/xtty/ui/tty/SnippetPicker.cpp
    src/xtty/ui/tty/FileBrowser.cpp
    src/xtty/ui/tty/App.cpp
    src/xtty/ui/tty/tools.cpp

    ## Command line
    src/xtty/ui/cli/Request.cpp
    src/xtty/ui/cli/run.cpp
    src/xtty/ui/cli/hosts.cpp
    src/xtty/ui/cli/doctor.cpp
    src/xtty/ui/cli/sessions.cpp
    src/xtty/ui/cli/daemon.cpp
    src/xtty/ui/cli/direct.cpp
    src/xtty/ui/cli/vault.cpp
    src/xtty/ui/cli/transfer.cpp
    src/xtty/ui/cli/snippets.cpp
    src/xtty/ui/cli/sharing.cpp
    src/xtty/ui/cli/status.cpp
)

set(SRC_GUI
    src/xtty/ui/gui/HostPanel.cpp
    src/xtty/ui/gui/MainWindow.cpp
    src/xtty/ui/gui/FilePanel.cpp
    src/xtty/ui/gui/tools.cpp
)

# =========================
# Targets
# =========================
add_library(${TARGET}_core STATIC ${SRC_CORE})
target_include_directories(${TARGET}_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${TARGET}_core PUBLIC utils::utils x::app x::term x::design x::security x::net)

add_library(${TARGET}_front STATIC ${SRC_FRONT})
target_link_libraries(${TARGET}_front PUBLIC ${TARGET}_core)
target_compile_definitions(${TARGET}_front PRIVATE XTTY_VERSION="${PROJECT_VERSION}")
set(XTTY_TARGETS ${TARGET}_core ${TARGET}_front)

# The web client, served by the daemon of the direct mode and loaded by the APK
x_web_pack(${TARGET}_front FOLDER ${CMAKE_SOURCE_DIR}/web NAME web)

if(TARGET x::ui)
    add_library(${TARGET}_gui STATIC ${SRC_GUI})
    target_link_libraries(${TARGET}_gui PUBLIC ${TARGET}_core x::ui)
    target_link_libraries(${TARGET}_front PUBLIC ${TARGET}_gui)
    target_compile_definitions(${TARGET}_front PRIVATE XTTY_GUI)
    list(APPEND XTTY_TARGETS ${TARGET}_gui)
elseif(XTTY_GUI)
    message(STATUS "xtty: graphical interface skipped (x::ui not found)")
endif()

add_executable(${TARGET} src/xtty/main.cpp)
target_link_libraries(${TARGET} PRIVATE ${TARGET}_front)
if(WIN32)
    target_sources(${TARGET} PRIVATE cmake/windows/xtty.rc) # application manifest: UTF-8
endif()

# =========================
# Tests
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release
# =========================
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET}
    VERBATIM
)

# =========================
# Modes
# =========================
include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
foreach(target ${XTTY_TARGETS} ${TARGET})
    x_build_types(${target})
endforeach()

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})
if(TARGET x::ui AND NOT WIN32)
    install(FILES packaging/${TARGET}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES web/icon.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME ${TARGET}.svg)
endif()

## Completions, written by the program itself (not when it is cross compiled)
if(NOT CMAKE_CROSSCOMPILING)
    set(XTTY_COMPLETIONS ${CMAKE_BINARY_DIR}/completions)
    add_custom_command(
        OUTPUT ${XTTY_COMPLETIONS}/${TARGET}.bash ${XTTY_COMPLETIONS}/_${TARGET} ${XTTY_COMPLETIONS}/${TARGET}.fish
        COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${TARGET}> -DOUTPUT=${XTTY_COMPLETIONS}
            -P ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        DEPENDS ${TARGET} ${CMAKE_SOURCE_DIR}/cmake/scripts/completions.cmake
        COMMENT "Shell completions of ${TARGET}"
        VERBATIM
    )
    add_custom_target(${TARGET}_completions ALL
        DEPENDS ${XTTY_COMPLETIONS}/${TARGET}.bash ${XTTY_COMPLETIONS}/_${TARGET} ${XTTY_COMPLETIONS}/${TARGET}.fish
    )
    install(FILES ${XTTY_COMPLETIONS}/${TARGET}.bash
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bash-completion/completions RENAME ${TARGET}
    )
    install(FILES ${XTTY_COMPLETIONS}/_${TARGET} DESTINATION ${CMAKE_INSTALL_DATADIR}/zsh/site-functions)
    install(FILES ${XTTY_COMPLETIONS}/${TARGET}.fish DESTINATION ${CMAKE_INSTALL_DATADIR}/fish/vendor_completions.d)
endif()

# =========================
# Package Building
# =========================
add_custom_target(package_release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target package --parallel
    VERBATIM
)

include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xtty
    STABLE ${XTTY_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
# DEB and Arch packages list no shared library by themselves, the MinGW ones none at all
set(XTTY_RPM openssh-clients openssl-libs)
set(XTTY_DEB openssh-client "libssl3 | libssl3t64")
set(XTTY_ARCH openssh openssl)
if(WIN32)
    set(XTTY_RPM mingw64-openssl) # OpenSSH is a part of Windows
    set(XTTY_DEB "")
    set(XTTY_ARCH "")
endif()
if(TARGET x::ui)
    if(WIN32)
        list(APPEND XTTY_RPM mingw64-qt6-qtbase)
    else()
        list(APPEND XTTY_DEB "libqt6widgets6t64 | libqt6widgets6")
        list(APPEND XTTY_ARCH qt6-base)
    endif()
endif()
x_package(NAME ${TARGET} SUMMARY "SSH client and terminal sessions that survive disconnects"
    RPM ${XTTY_RPM}
    DEB ${XTTY_DEB}
    ARCH ${XTTY_ARCH}
)
x_packaging_end()
