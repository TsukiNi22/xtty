/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Panes.cpp

File Description:
##  Panes and their sessions, over a fake terminal
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/Panes.hpp"
#include <x/testkit/term/FakePty.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <memory>
#include <vector>

namespace {

xtty::host::Host remote(void)
{
    xtty::host::Host host;

    host.name = "web";
    host.address = "example.org";
    return host;
}

} // namespace

TEST(Launch, RunsSshWithTheArgumentsOfTheHost)
{
    const x::term::PtyOptions options = xtty::session::launch_options(remote(), [](std::string_view) {return std::optional<xtty::host::Host>();}, {}, {80, 24});

    EXPECT_EQ(options.program, "ssh");
    ASSERT_FALSE(options.arguments.empty());
    EXPECT_EQ(options.arguments.back(), "example.org");
}

TEST(Launch, RefusesADirectHostWithoutItsClient)
{
    xtty::host::Host host = remote();
    const xtty::session::Launcher launcher = xtty::session::process_launcher([](std::string_view) {return std::optional<xtty::host::Host>();});

    host.transport = xtty::host::Transport::Direct;
    EXPECT_THROW((void)launcher(host, {}, {80, 24}), utils::exception::ErrorException);
}

TEST(Panes, OpensAndClosesASession)
{
    std::vector<x::testkit::FakePty*> started;
    xtty::session::Panes panes(xtty::session::process_launcher(
        [](std::string_view) {return std::optional<xtty::host::Host>();},
        [&started]() {
            std::unique_ptr<x::testkit::FakePty> pty = std::make_unique<x::testkit::FakePty>();
            started.push_back(pty.get());
            return pty;
        }));

    ASSERT_NE(panes.open(1, remote(), {80, 24}), nullptr);
    ASSERT_EQ(started.size(), 1U);
    EXPECT_EQ(started.front()->options()->program, "ssh");
    ASSERT_NE(panes.find(1), nullptr);
    EXPECT_EQ(panes.title(1), "web");
    EXPECT_TRUE(panes.close(1));
    EXPECT_FALSE(panes.close(1));
}

TEST(Panes, GivesEachDurablePaneItsOwnSession)
{
    std::vector<x::testkit::FakePty*> started;
    xtty::session::Panes panes(xtty::session::process_launcher(
        [](std::string_view) {return std::optional<xtty::host::Host>();},
        [&started]() {
            std::unique_ptr<x::testkit::FakePty> pty = std::make_unique<x::testkit::FakePty>();
            started.push_back(pty.get());
            return pty;
        }));
    xtty::host::Host host = remote();

    host.persist = xtty::host::Persist::Auto;
    ASSERT_NE(panes.open(1, host, {80, 24}), nullptr);
    ASSERT_NE(panes.open(2, host, {80, 24}), nullptr);
    ASSERT_EQ(started.size(), 2U);
    ASSERT_FALSE(started.back()->options()->arguments.empty());
    EXPECT_NE(started.back()->options()->arguments.back().find("main-2"), std::string::npos);
}
