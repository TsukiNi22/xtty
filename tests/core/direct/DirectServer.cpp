/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file DirectServer.cpp

File Description:
##  Who finds a place on the direct server: the decision alone, nothing listens
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectServer.hpp"
#include <gtest/gtest.h>

TEST(DirectServer, CountsTheWaitingDevicesOfEachAddress)
{
    EXPECT_TRUE(xtty::direct::has_place("192.0.2.1", 0, 0));
    EXPECT_TRUE(xtty::direct::has_place("192.0.2.1", 7, 7));
    EXPECT_FALSE(xtty::direct::has_place("192.0.2.1", 8, 8));
    EXPECT_FALSE(xtty::direct::has_place("2001:db8::1", 8, 8));
    // Another address keeps its own places, until the total is reached
    EXPECT_TRUE(xtty::direct::has_place("192.0.2.2", 8, 0));
    EXPECT_FALSE(xtty::direct::has_place("192.0.2.2", 32, 0));
}

TEST(DirectServer, OnlyCountsTheTotalForThisComputer)
{
    for (const char* address: {"127.0.0.1", "127.8.9.1", "::1"}) {
        EXPECT_TRUE(xtty::direct::has_place(address, 31, 31)) << address;
        EXPECT_FALSE(xtty::direct::has_place(address, 32, 32)) << address;
    }
}
