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
##  Who finds a place on the direct server and how a device is named: the decisions alone, nothing listens
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/direct/DirectServer.hpp"
#include <gtest/gtest.h>
#include <string>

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

TEST(DirectServer, ShowsTheNameOfADevicePrintable)
{
    EXPECT_EQ(xtty::direct::device_label("ph\x1bone\r\n\x7f"), "phone");
    EXPECT_EQ(xtty::direct::device_label("a\xc2\x9b" "b\xc2\x80" "c"), "abc");
    EXPECT_EQ(xtty::direct::device_label("T\xc3\xa9l\xc3\xa9phone \xc2\xa9"), "T\xc3\xa9l\xc3\xa9phone \xc2\xa9");
}

TEST(DirectServer, CutsTheNameOfADeviceBetweenTwoCharacters)
{
    const std::string name = std::string(63, 'a') + "\xc3\xa9";

    EXPECT_EQ(xtty::direct::device_label(name), std::string(63, 'a'));
    EXPECT_EQ(xtty::direct::device_label(std::string(100, 'a')), std::string(64, 'a'));
}
