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
##  @file HostStore.cpp

File Description:
##  Address book: add, replace, remove, search, damaged file
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/host/HostStore.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

namespace {

class Memory final: public xtty::host::IStorage {
    public:
        std::optional<std::string> content;

        std::optional<std::string> read(void) override {return this->content;};
        void write(const std::string& text) override   {this->content = text;};
};

xtty::host::Host host_named(const std::string& name)
{
    xtty::host::Host host;

    host.name = name;
    host.address = name + ".example.org";
    return host;
}

} // namespace

TEST(HostStore, KeepsHostsSortedAndSaved)
{
    Memory memory;
    xtty::host::HostStore store(memory);

    store.put(host_named("web"));
    store.put(host_named("db"));
    ASSERT_EQ(store.hosts().size(), 2U);
    EXPECT_EQ(store.hosts().front().name, "db");

    xtty::host::HostStore other(memory);
    other.load();
    ASSERT_EQ(other.hosts().size(), 2U);
    EXPECT_EQ(other.find("web")->address, "web.example.org");
}

TEST(HostStore, ReplacesAndRemoves)
{
    Memory memory;
    xtty::host::HostStore store(memory);
    xtty::host::Host web = host_named("web");

    store.put(web);
    web.port = 2222;
    store.put(web);
    ASSERT_EQ(store.hosts().size(), 1U);
    EXPECT_EQ(store.find("web")->port, 2222);
    EXPECT_TRUE(store.remove("web"));
    EXPECT_FALSE(store.remove("web"));
    EXPECT_FALSE(store.find("web").has_value());
}

TEST(HostStore, SearchesWithEveryWord)
{
    Memory memory;
    xtty::host::HostStore store(memory);
    xtty::host::Host web = host_named("web");

    web.tags = {"prod"};
    store.put(web);
    store.put(host_named("db"));
    EXPECT_EQ(store.search("").size(), 2U);
    ASSERT_EQ(store.search("web prod").size(), 1U);
    EXPECT_TRUE(store.search("web staging").empty());
}

TEST(HostStore, LeavesADamagedBookAlone)
{
    Memory memory;

    memory.content = "not json";

    xtty::host::HostStore store(memory);
    EXPECT_ANY_THROW(store.load());
    EXPECT_EQ(memory.content, "not json");
}
