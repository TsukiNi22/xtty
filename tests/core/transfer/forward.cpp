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
##  @file forward.cpp

File Description:
##  Forwardings: text, arguments of ssh, exposure
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/transfer/forward.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

TEST(Forward, ReadsTheThreeKinds)
{
    const std::optional<xtty::transfer::Forward> local = xtty::transfer::parse_forward("L:8080:localhost:80");

    ASSERT_TRUE(local.has_value());
    EXPECT_EQ(local->port, 8080);
    EXPECT_EQ(local->target, "localhost");
    EXPECT_EQ(local->targetPort, 80);
    EXPECT_FALSE(xtty::transfer::is_exposed(*local));
    EXPECT_EQ(xtty::transfer::parse_forward(xtty::transfer::forward_text(*local)), local);
    EXPECT_TRUE(xtty::transfer::parse_forward("R:9000:localhost:3000").has_value());
    EXPECT_TRUE(xtty::transfer::parse_forward("D:1080").has_value());
}

TEST(Forward, RefusesWrongText)
{
    for (const char* text: {"", "L", "L:80", "X:80:host:80", "L:0:host:80", "L:80:host:99999", "D:abc"})
        EXPECT_FALSE(xtty::transfer::parse_forward(text).has_value()) << text;
}

TEST(Forward, BuildsTheArgumentsOfSsh)
{
    const std::vector<std::string> words = xtty::transfer::forward_arguments(*xtty::transfer::parse_forward("D:1080"));

    ASSERT_EQ(words.size(), 2U);
    EXPECT_EQ(words.front(), "-D");
}
