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
##  @file link.cpp

File Description:
##  The client side of a daemon, over a local socket in a sandbox
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/link.hpp"
#include <x/net/socket/Local.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <string>
#include <memory>
#include <vector>

TEST(DaemonLink, CarriesTheFramesBothWays)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path() / "daemon.sock";
    x::net::LocalListener listener(file);
    const std::unique_ptr<xtty::session::DaemonLink> link = xtty::session::reach_daemon(file, false);

    ASSERT_NE(link, nullptr);

    std::optional<x::net::LocalStream> daemon = listener.accept();
    std::vector<xtty::session::Frame> frames;
    xtty::session::FrameReader reader;

    ASSERT_TRUE(daemon.has_value());
    link->send({{"t", "list"}});
    link->sendData("ls\n");
    for (int i = 0; i < 10 && frames.size() < 2; ++i) {
        std::string bytes;

        ASSERT_TRUE(daemon->receive(bytes, std::chrono::seconds(1)));
        reader.feed(bytes);
        while (const std::optional<xtty::session::Frame> frame = reader.next())
            frames.push_back(*frame);
    }
    ASSERT_EQ(frames.size(), 2U);
    EXPECT_EQ(frames[0].type, xtty::session::FrameType::Control);
    EXPECT_EQ(frames[1].type, xtty::session::FrameType::Data);
    EXPECT_EQ(frames[1].payload, "ls\n");

    ASSERT_TRUE(daemon->send(xtty::session::encode_control({{"t", "ok"}})));

    const std::optional<xtty::session::Frame> answer = link->receive(std::chrono::seconds(1));

    ASSERT_TRUE(answer.has_value());
    EXPECT_EQ(answer->type, xtty::session::FrameType::Control);
    daemon.reset();
    EXPECT_FALSE(link->receive(std::chrono::seconds(1)).has_value());
    EXPECT_TRUE(link->closed());
}

TEST(DaemonLink, FindsNoDaemonWithoutStartingOne)
{
    const x::testkit::Sandbox sandbox;

    EXPECT_EQ(xtty::session::reach_daemon(sandbox.path() / "daemon.sock", false), nullptr);
}
