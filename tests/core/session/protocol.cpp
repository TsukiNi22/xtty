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
##  @file protocol.cpp

File Description:
##  Frames of the daemon: cut, joined and refused
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/protocol.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

TEST(Protocol, ReadsAFrameSentByteByByte)
{
    const std::string sent = xtty::session::encode_frame(xtty::session::FrameType::Data, "hello");
    xtty::session::FrameReader reader;

    for (std::size_t i = 0; i + 1 < sent.size(); ++i) {
        reader.feed(sent.substr(i, 1));
        EXPECT_FALSE(reader.next().has_value());
    }
    reader.feed(sent.substr(sent.size() - 1));

    const std::optional<xtty::session::Frame> frame = reader.next();

    ASSERT_TRUE(frame.has_value());
    EXPECT_EQ(frame->type, xtty::session::FrameType::Data);
    EXPECT_EQ(frame->payload, "hello");
    EXPECT_FALSE(reader.next().has_value());
}

TEST(Protocol, ReadsTwoFramesReceivedAtOnce)
{
    xtty::session::FrameReader reader;

    reader.feed(xtty::session::encode_control({{"t", "list"}}) + xtty::session::encode_frame(xtty::session::FrameType::Data, ""));

    const std::optional<xtty::session::Frame> first = reader.next();
    const std::optional<xtty::session::Frame> second = reader.next();

    ASSERT_TRUE(first.has_value() && second.has_value());
    EXPECT_EQ(first->type, xtty::session::FrameType::Control);
    EXPECT_EQ(second->type, xtty::session::FrameType::Data);
    EXPECT_TRUE(second->payload.empty());
}

TEST(Protocol, RefusesAnUnknownTypeAndATooLargePayload)
{
    xtty::session::FrameReader unknown;
    xtty::session::FrameReader large;

    unknown.feed(std::string("\x00\x00\x00\x01\x09x", 6));
    EXPECT_THROW((void)unknown.next(), utils::exception::ErrorException);
    large.feed(std::string("\xff\xff\xff\xff\x02", 5));
    EXPECT_THROW((void)large.next(), utils::exception::ErrorException);
}

TEST(Protocol, KeepsOnlyObjectsWithAKind)
{
    EXPECT_TRUE(xtty::session::parse_control(R"({"t":"list"})").has_value());
    EXPECT_FALSE(xtty::session::parse_control("[1]").has_value());
    EXPECT_FALSE(xtty::session::parse_control(R"({"t":1})").has_value());
    EXPECT_FALSE(xtty::session::parse_control("not json").has_value());
}

TEST(Protocol, ReadsMembersOfTheExpectedTypeOnly)
{
    const x::app::Value message = {{"name", "main"}, {"cols", 80}, {"rows", "24"}};

    EXPECT_EQ(xtty::session::text_member(message, "name"), "main");
    EXPECT_EQ(xtty::session::text_member(message, "cols"), "");
    EXPECT_EQ(xtty::session::number_member(message, "cols", 2, 1000, 10), 80);
    EXPECT_EQ(xtty::session::number_member(message, "cols", 2, 40, 10), 10);
    EXPECT_EQ(xtty::session::number_member(message, "rows", 1, 1000, 10), 10);
}
