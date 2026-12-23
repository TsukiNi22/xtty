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
##  @file DirectLink.cpp

File Description:
##  What the client of a direct host refuses before touching the network
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectLink.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>

TEST(DirectLink, AimsAtTheDefaultPortOfTheDaemon)
{
    xtty::host::Host host;

    host.address = "example.org";
    EXPECT_EQ(xtty::direct::target_of(host, "known.json").port, xtty::settings::DIRECT_PORT);
    host.port = 5000;
    EXPECT_EQ(xtty::direct::target_of(host, "known.json").port, 5000);
    EXPECT_EQ(xtty::direct::target_of(host, "known.json").address, "example.org");
}

TEST(DirectLink, RefusesAHostItIsNotPairedWith)
{
    const x::testkit::Sandbox sandbox;
    xtty::direct::DirectLink link;
    xtty::host::Host host;

    host.address = "example.org";
    EXPECT_THROW(link.open(xtty::direct::target_of(host, sandbox.path() / "known.json")), utils::exception::ErrorException);
    EXPECT_THROW(link.send({{"t", "list"}}), utils::exception::ErrorException);
}
