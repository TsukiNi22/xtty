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
##  @file NoticeReader.cpp

File Description:
##  Notices read from the output of a session: commands, messages, bells
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/notify/NoticeReader.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <vector>

namespace {

constexpr std::chrono::seconds LONGER{10};

std::chrono::steady_clock::time_point at(const int second)
{
    return std::chrono::steady_clock::time_point{} + std::chrono::hours(1) + std::chrono::seconds(second);
}

} // namespace

TEST(Notices, TellsTheEndOfALongCommandCutBetweenTwoReads)
{
    xtty::notify::NoticeReader reader;

    EXPECT_TRUE(reader.read("\x1b]133;C\x07 building", at(0), LONGER).empty());
    EXPECT_TRUE(reader.read("\x1b]133;", at(12), LONGER).empty());

    const std::vector<xtty::notify::Notice> notices = reader.read("D;2\x1b\\", at(12), LONGER);

    ASSERT_EQ(notices.size(), 1U);
    EXPECT_EQ(notices.front().kind, xtty::notify::Kind::Command);
    EXPECT_EQ(notices.front().code, 2);
    EXPECT_EQ(notices.front().seconds, 12);
}

TEST(Notices, IgnoresTheShortCommandsAndTheEndWithoutStart)
{
    xtty::notify::NoticeReader reader;

    EXPECT_TRUE(reader.read("\x1b]133;C\x07\x1b]133;D;0\x07", at(0), LONGER).empty());
    EXPECT_TRUE(reader.read("\x1b]133;D;0\x07", at(100), LONGER).empty());
    EXPECT_TRUE(reader.read("\x1b]133;C\x07", at(100), std::chrono::seconds(0)).empty());
    EXPECT_TRUE(reader.read("\x1b]133;D;0\x07", at(500), std::chrono::seconds(0)).empty());
}

TEST(Notices, ReadsTheMessagesOfAProgramWithoutTheirControls)
{
    xtty::notify::NoticeReader reader;
    const std::vector<xtty::notify::Notice> notices = reader.read("\x1b]9;do\x01ne\x07\x1b]777;notify;Tests;all good\x07\x1b]9;4;1;50\x07", at(0), LONGER);

    ASSERT_EQ(notices.size(), 2U);
    EXPECT_EQ(notices[0].body, "done");
    EXPECT_EQ(notices[1].title, "Tests");
    EXPECT_EQ(notices[1].body, "all good");
}

TEST(Notices, RingsOnceForABurstOfBells)
{
    xtty::notify::NoticeReader reader;

    EXPECT_EQ(reader.read("\x07\x07\x07", at(0), LONGER).size(), 1U);
    EXPECT_EQ(reader.read("\x07", at(3), LONGER).size(), 1U);
}

TEST(Notices, DropsASequenceAfterLostBytes)
{
    xtty::notify::NoticeReader reader;

    EXPECT_TRUE(reader.read("\x1b]9;hal", at(0), LONGER).empty());
    reader.reset();
    EXPECT_TRUE(reader.read("f a message", at(0), LONGER).empty());
}

TEST(Notices, GivesTheIntegrationOfTheKnownShells)
{
    EXPECT_TRUE(xtty::notify::shell_integration("bash").has_value());
    EXPECT_TRUE(xtty::notify::shell_integration("zsh").has_value());
    EXPECT_TRUE(xtty::notify::shell_integration("fish").has_value());
    EXPECT_FALSE(xtty::notify::shell_integration("tcsh").has_value());
}
