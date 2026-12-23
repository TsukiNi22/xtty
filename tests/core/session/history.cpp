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
##  @file history.cpp

File Description:
##  Rows of a screen and its history, searched from the newest
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/history.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

namespace {

// Three rows in sight, five lines written: two are in the history
x::term::Vt written(void)
{
    x::term::Vt screen(x::term::Size{20, 3}, 100);

    screen.feed("Alpha\r\nbeta\r\ngamma beta\r\ndelta\r\nepsilon");
    return screen;
}

} // namespace

TEST(History, ReadsTheHistoryThenTheScreen)
{
    const x::term::Vt screen = written();

    ASSERT_EQ(xtty::history::row_count(screen), 5U);
    EXPECT_EQ(xtty::history::row_text(screen, 0), "Alpha");
    EXPECT_EQ(xtty::history::row_text(screen, 4), "epsilon");
}

TEST(History, FindsTheMatchAboveTheLastOne)
{
    const x::term::Vt screen = written();
    const std::optional<std::size_t> first = xtty::history::find_row(screen, "beta", xtty::history::row_count(screen));

    ASSERT_EQ(first, 2U);
    EXPECT_EQ(xtty::history::find_row(screen, "beta", *first), 1U);
    EXPECT_FALSE(xtty::history::find_row(screen, "beta", 1).has_value());
}

TEST(History, IgnoresTheCaseUnlessACapitalIsTyped)
{
    const x::term::Vt screen = written();
    const std::size_t end = xtty::history::row_count(screen);

    EXPECT_EQ(xtty::history::find_row(screen, "alpha", end), 0U);
    EXPECT_FALSE(xtty::history::find_row(screen, "Beta", end).has_value());
    EXPECT_FALSE(xtty::history::find_row(screen, "", end).has_value());
}

TEST(History, ScrollsUntilTheRowIsInSight)
{
    const x::term::Vt screen = written();

    EXPECT_EQ(xtty::history::scroll_to(screen, 4), 0U);
    EXPECT_EQ(xtty::history::scroll_to(screen, 0), 2U);
}
