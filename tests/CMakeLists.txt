#**************************************************************#
#Edition:
#**  23/12/2026 by Tsukini
#
#File Name:
#**  CMakeLists.txt
#
#File Description:
#**  Unit tests of xtty (GoogleTest): no network, no real host, no display
#**************************************************************#
set(TARGET unit_tests)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination

find_package(GTest REQUIRED)

# Explicit list: a new test file is added here
set(SRC
    # Core
    core/host/Host.cpp
    core/host/HostStore.cpp
    core/host/ssh_config.cpp
    core/host/keys.cpp
    core/host/status.cpp
    core/transfer/forward.cpp
    core/transfer/sftp.cpp
    core/snippet/Snippet.cpp
    core/snippet/broadcast.cpp
    core/ssh/command.cpp
    core/layout/Layout.cpp
    core/session/Panes.cpp
    core/session/history.cpp
    core/session/protocol.cpp
    core/session/Hub.cpp
    core/session/reports.cpp
    core/session/share.cpp
    core/session/record.cpp
    core/session/audit.cpp
    core/session/viewers.cpp
    core/session/predict.cpp
    core/session/DaemonPty.cpp
    core/notify/NoticeReader.cpp
    core/direct/DirectLink.cpp
    core/direct/DirectServer.cpp
    core/vault/Vault.cpp
    core/settings/Settings.cpp

    # Command line
    ui/cli/Request.cpp
)
# Not under wine, which has no local socket (AF_UNIX): link.cpp listens on one (tried on Windows by the smoke of the CI)
if(NOT WIN32)
    list(APPEND SRC core/session/link.cpp)
endif()

add_executable(${TARGET} ${SRC})
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${TARGET} PRIVATE
    ${PROJECT_NAME}_front
    x::testkit
    x::testkit_term
    GTest::gtest
    GTest::gtest_main
)
target_compile_options(${TARGET} PRIVATE -g -ggdb3)

include(GoogleTest)
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST)
