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
##  @file share.cpp

File Description:
##  Links of the sessions: made once, found by their token, revoked together
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/share.hpp"
#include <gtest/gtest.h>
#include <string>

TEST(ShareBookTest, MakesOneLinkByRight)
{
    xtty::session::ShareBook book;
    const xtty::session::Share read = book.create("main", false);
    const xtty::session::Share typed = book.create("main", true);

    EXPECT_EQ(read.token.size(), 32U);
    EXPECT_NE(read.token, typed.token);
    EXPECT_EQ(book.create("main", false).token, read.token);
    EXPECT_EQ(book.all().size(), 2U);
}

TEST(ShareBookTest, FindsOnlyAWholeToken)
{
    xtty::session::ShareBook book;
    const xtty::session::Share share = book.create("main", true);

    ASSERT_TRUE(book.find(share.token).has_value());
    EXPECT_EQ(book.find(share.token)->session, "main");
    EXPECT_TRUE(book.find(share.token)->control);
    EXPECT_FALSE(book.find("").has_value());
    EXPECT_FALSE(book.find(share.token.substr(0, 31)).has_value());
}

TEST(ShareBookTest, RevokesEveryLinkOfOneSession)
{
    xtty::session::ShareBook book;
    const std::string token = book.create("main", false).token;

    (void)book.create("main", true);
    (void)book.create("logs", false);
    EXPECT_EQ(book.revoke("main"), 2U);
    EXPECT_EQ(book.revoke("main"), 0U);
    EXPECT_FALSE(book.find(token).has_value());
    EXPECT_EQ(book.all().size(), 1U);
}
