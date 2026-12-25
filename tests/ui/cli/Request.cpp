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
##  @file Request.cpp

File Description:
##  Command line: words and flags
\**************************************************************/

#define _Arguments
#include <utils/utils.hpp>
#include "xtty/ui/cli/commands.hpp"
#include "xtty/ui/cli/Request.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

namespace {

xtty::cli::Request request_of(std::vector<std::string> words)
{
    std::vector<char*> argv;
    utils::arguments::ArgParser parser("xtty", "");

    for (std::string& word: words)
        argv.push_back(word.data());
    xtty::cli::set_flags(parser);
    return xtty::cli::parse_request(parser, static_cast<int>(argv.size()), argv.data());
}

} // namespace

TEST(Request, SeparatesWordsFromFlags)
{
    const xtty::cli::Request request = request_of({"xtty", "host", "add", "web", "admin@example.org", "--tag", "prod", "--tag", "eu", "--persist"});

    EXPECT_EQ(request.words, (std::vector<std::string>{"host", "add", "web", "admin@example.org"}));
    EXPECT_EQ(request.values("tag"), (std::vector<std::string>{"prod", "eu"}));
    EXPECT_TRUE(request.has("persist"));
    EXPECT_FALSE(request.has("local"));
    EXPECT_EQ(request.word(9), "");
}

TEST(Request, KeepsEveryValueOfARepeatedFlag)
{
    const xtty::cli::Request request = request_of({"xtty", "connect", "-J", "a", "--jump=b", "--forward", "D:1", "-f", "D:2", "web"});

    EXPECT_EQ(request.words, (std::vector<std::string>{"connect", "web"}));
    EXPECT_EQ(request.values("jump"), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(request.values("forward"), (std::vector<std::string>{"D:1", "D:2"}));
}

TEST(Request, EndsWellAfterTheHelp)
{
    std::string name = "xtty";
    std::string flag = "--help";
    std::vector<char*> argv = {name.data(), flag.data()};

    testing::internal::CaptureStdout();
    const int status = xtty::cli::run(static_cast<int>(argv.size()), argv.data());
    const std::string printed = testing::internal::GetCapturedStdout();

    EXPECT_EQ(status, 0);
    EXPECT_NE(printed.find("ENVIRONMENT"), std::string::npos);
}

TEST(Request, RefusesAnUnknownFlag)
{
    EXPECT_ANY_THROW((void)request_of({"xtty", "--nope"}));
}
