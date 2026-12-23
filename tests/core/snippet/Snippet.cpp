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
##  @file Snippet.cpp

File Description:
##  Variables of a command, the library saved and searched
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/snippet/Snippet.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

namespace {

class Memory final: public xtty::host::IStorage {
    public:
        std::optional<std::string> content;

        std::optional<std::string> read(void) override {return this->content;};
        void write(const std::string& text) override   {this->content = text;};
};

} // namespace

TEST(Snippet, FindsEachVariableOnce)
{
    const std::vector<xtty::snippet::Variable> variables = xtty::snippet::variables_of("tail -n {{lines:20}} {{file}} {{file}}");

    ASSERT_EQ(variables.size(), 2U);
    EXPECT_EQ(variables.front().name, "lines");
    EXPECT_EQ(variables.front().fallback, "20");
    EXPECT_TRUE(variables.front().optional);
    EXPECT_FALSE(variables.back().optional);
}

TEST(Snippet, ExpandsWithValuesAndDefaults)
{
    EXPECT_EQ(xtty::snippet::expand("tail -n {{lines:20}} {{file}}", {{"file", "log"}}), "tail -n 20 log");
    EXPECT_FALSE(xtty::snippet::expand("cat {{file}}", {}).has_value());
    EXPECT_EQ(xtty::snippet::expand("docker ps --format '{{.Names}}'", {}), "docker ps --format '{{.Names}}'");
}

TEST(Snippet, RefusesWhatWouldRunByItself)
{
    EXPECT_TRUE(xtty::snippet::check_snippet({"two words", "ls", ""}).has_value());
    EXPECT_TRUE(xtty::snippet::check_snippet({"-n", "ls", ""}).has_value());
    EXPECT_TRUE(xtty::snippet::check_snippet({"list", "ls\nrm x", ""}).has_value());
    EXPECT_FALSE(xtty::snippet::check_snippet({"list", "ls\t-l", ""}).has_value());
}

TEST(SnippetStore, SavesSearchesAndRemoves)
{
    Memory memory;
    xtty::snippet::SnippetStore store(memory);

    store.put({"logs", "journalctl -f", "follow the journal"});
    store.put({"disk", "df -h", ""});

    xtty::snippet::SnippetStore other(memory);
    other.load();
    ASSERT_EQ(other.snippets().size(), 2U);
    EXPECT_EQ(other.snippets().front().name, "disk");
    ASSERT_EQ(other.search("FOLLOW journal").size(), 1U);
    EXPECT_TRUE(other.remove("disk"));
    EXPECT_FALSE(other.remove("disk"));
    EXPECT_FALSE(other.find("disk").has_value());
    EXPECT_ANY_THROW(other.put({"", "ls", ""}));
}

TEST(SnippetStore, LeavesADamagedFileAsItIs)
{
    Memory memory;

    memory.content = "{broken";

    xtty::snippet::SnippetStore store(memory);
    EXPECT_ANY_THROW(store.load());
    EXPECT_EQ(memory.content, "{broken");
}
