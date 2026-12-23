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
##  @file status.cpp

File Description:
##  Ports, Wake-on-LAN addresses and packets; nothing is sent on a network
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/settings/Settings.hpp"
#include "xtty/core/host/status.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>

TEST(StatusTest, KnowsThePortOfAHost)
{
    xtty::host::Host host;

    EXPECT_EQ(xtty::host::service_port(host), 22);
    host.transport = xtty::host::Transport::Direct;
    EXPECT_EQ(xtty::host::service_port(host), xtty::settings::DIRECT_PORT);
    host.port = 2222;
    EXPECT_EQ(xtty::host::service_port(host), 2222);
}

TEST(StatusTest, DoesNotGuessWhatItCannotReach)
{
    xtty::host::Host local;
    local.transport = xtty::host::Transport::Local;
    xtty::host::Host behind;
    behind.address = "inside.invalid";
    behind.jumps = {"bastion"};

    const std::vector<xtty::host::Reach> found = xtty::host::reach_all({local, behind}, std::chrono::milliseconds(10));
    ASSERT_EQ(found.size(), 2U);
    EXPECT_EQ(found[0], xtty::host::Reach::Unknown);
    EXPECT_EQ(found[1], xtty::host::Reach::Unknown);
    EXPECT_EQ(xtty::host::reach_name(found[0]), "unknown");
    EXPECT_EQ(xtty::host::reach_name(xtty::host::Reach::Up), "up");
}

TEST(StatusTest, ReadsAMacAddress)
{
    ASSERT_TRUE(xtty::host::parse_mac("00:1a:2B:3c:4d:5e").has_value());
    EXPECT_EQ(*xtty::host::parse_mac("00-1a-2b-3c-4d-5e"), (xtty::host::Mac{0x00, 0x1a, 0x2b, 0x3c, 0x4d, 0x5e}));
    EXPECT_FALSE(xtty::host::parse_mac("").has_value());
    EXPECT_FALSE(xtty::host::parse_mac("00:1a:2b:3c:4d").has_value());
    EXPECT_FALSE(xtty::host::parse_mac("00:1a:2b:3c:4d:zz").has_value());
    EXPECT_FALSE(xtty::host::parse_mac("00.1a.2b.3c.4d.5e").has_value());
}

TEST(StatusTest, BuildsTheMagicPacket)
{
    const std::string packet = xtty::host::magic_packet({1, 2, 3, 4, 5, 6});

    ASSERT_EQ(packet.size(), 102U);
    EXPECT_EQ(packet.substr(0, 6), std::string(6, '\xff'));
    EXPECT_EQ(packet.substr(96), std::string("\x01\x02\x03\x04\x05\x06", 6));
}

TEST(StatusTest, RefusesABadBroadcastAddress)
{
    EXPECT_THROW(xtty::host::wake({1, 2, 3, 4, 5, 6}, "not an address"), utils::exception::ErrorException);
}
