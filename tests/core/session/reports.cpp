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
##  @file reports.cpp

File Description:
##  Queries removed from the output of a session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/reports.hpp"
#include <gtest/gtest.h>
#include <string>

TEST(Reports, RemovesTheQueriesAndKeepsTheRest)
{
    xtty::session::ReportFilter filter;

    EXPECT_EQ(filter.filter("a\x1b[6nb\x1b[cc\x1b[>0cd\x1b[?6ne"), "abcde"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    EXPECT_EQ(filter.filter("\x1b[31mred\x1b[0m"), "\x1b[31mred\x1b[0m"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
}

TEST(Reports, HoldsASequenceCutBetweenTwoReads)
{
    xtty::session::ReportFilter filter;

    EXPECT_EQ(filter.filter("a\x1b["), "a"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    EXPECT_EQ(filter.filter("6nb"), "b");
    EXPECT_EQ(filter.filter("\x1b"), "");
    EXPECT_EQ(filter.filter("[1;2H"), "\x1b[1;2H"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
}

TEST(Reports, DoesNotHoldAnEndlessSequence)
{
    xtty::session::ReportFilter filter;
    const std::string long_one = "\x1b[" + std::string(64, '1'); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked

    EXPECT_EQ(filter.filter(long_one), long_one);
}
