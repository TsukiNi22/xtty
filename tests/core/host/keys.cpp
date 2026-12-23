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
##  @file keys.cpp

File Description:
##  Keys of a folder and of the agent, with fake public keys
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/host/keys.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <vector>

TEST(Keys, ScansThePairsOnly)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("id_a")) << "private";
    std::ofstream(sandbox.path("id_a.pub")) << "ssh-ed25519 AAAAfake me@laptop\n";
    std::ofstream(sandbox.path("lonely.pub")) << "ssh-ed25519 AAAAother\n";

    const std::vector<xtty::host::Key> keys = xtty::host::scan_keys(sandbox.path());
    ASSERT_EQ(keys.size(), 1U);
    EXPECT_EQ(keys.front().type, "ssh-ed25519");
    EXPECT_EQ(keys.front().comment, "me@laptop");
    EXPECT_FALSE(keys.front().hardware);
}

TEST(Keys, MatchesTheAgentByTheKeyItself)
{
    const x::testkit::Sandbox sandbox;

    std::ofstream(sandbox.path("id_a")) << "private";
    std::ofstream(sandbox.path("id_a.pub")) << "ssh-ed25519 AAAAfake old-comment\n";

    const std::vector<xtty::host::Key> keys = xtty::host::list_keys(sandbox.path(),
        "ssh-ed25519 AAAAfake new-comment\nsk-ssh-ed25519@openssh.com AAAAsk token\nThe agent has no identities.\n");
    ASSERT_EQ(keys.size(), 2U);
    EXPECT_TRUE(keys[0].agent);
    EXPECT_TRUE(keys[1].hardware);
    EXPECT_TRUE(keys[1].file.empty());
}
