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
##  @file Vault.cpp

File Description:
##  The vault: password, keys and address book, in a sandbox
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/vault/Vault.hpp"
#include <x/app/paths/files.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <string>

namespace {

constexpr x::security::Argon2Cost FAST{64, 1, 1}; // tests only

} // namespace

TEST(Vault, OpensWithItsPasswordOnly)
{
    const x::testkit::Sandbox sandbox;
    xtty::vault::Vault vault(sandbox.path() / "vault.json");

    vault.create("long enough", {"the book", {}}, FAST);
    vault.addKey("id_test", "not a real key");
    vault.lock();
    EXPECT_FALSE(vault.unlocked());
    EXPECT_TRUE(vault.content().hosts.empty());
    EXPECT_FALSE(vault.open("wrong password"));
    ASSERT_TRUE(vault.open("long enough"));
    EXPECT_EQ(vault.content().hosts, "the book");
    ASSERT_EQ(vault.content().keys.size(), 1U);
    EXPECT_EQ(vault.content().keys.front().data, "not a real key");
}

TEST(Vault, WritesNothingReadable)
{
    const x::testkit::Sandbox sandbox;
    xtty::vault::Vault vault(sandbox.path() / "vault.json");

    vault.create("long enough", {"marker-of-the-book", {}}, FAST);

    const std::optional<std::string> file = x::app::read_file(sandbox.path() / "vault.json");

    ASSERT_TRUE(file.has_value());
    EXPECT_EQ(file->find("marker-of-the-book"), std::string::npos);
}

TEST(Vault, RefusesAShortPasswordASecondVaultAndADamagedFile)
{
    const x::testkit::Sandbox sandbox;
    xtty::vault::Vault vault(sandbox.path() / "vault.json");

    EXPECT_THROW(vault.create("short", {}, FAST), utils::exception::ErrorException);
    EXPECT_FALSE(vault.exists());
    vault.create("long enough", {}, FAST);
    EXPECT_THROW(vault.create("long enough", {}, FAST), utils::exception::ErrorException);
    x::app::write_file(sandbox.path() / "vault.json", "{\"version\":1}", x::app::Access::Private);
    EXPECT_THROW((void)vault.open("long enough"), utils::exception::ErrorException);
}

TEST(Vault, ChangesThePasswordAndRemovesAKey)
{
    const x::testkit::Sandbox sandbox;
    xtty::vault::Vault vault(sandbox.path() / "vault.json");

    vault.create("long enough", {}, FAST);
    vault.addKey("a", "data");
    EXPECT_THROW(vault.addKey("a", "other"), utils::exception::ErrorException);
    EXPECT_TRUE(vault.removeKey("a"));
    EXPECT_FALSE(vault.removeKey("a"));
    vault.changePassword("another one");
    vault.lock();
    EXPECT_FALSE(vault.open("long enough"));
    EXPECT_TRUE(vault.open("another one"));
}

TEST(BookStorage, UsesTheVaultWhenThereIsOne)
{
    const x::testkit::Sandbox sandbox;
    xtty::vault::Vault vault(sandbox.path() / "vault.json");
    xtty::vault::BookStorage storage(sandbox.path() / "hosts.json", vault);

    storage.write("plain");
    EXPECT_EQ(storage.read(), "plain");
    vault.create("long enough", {"", {}}, FAST);
    EXPECT_FALSE(storage.read().has_value());
    storage.write("hidden");
    EXPECT_EQ(x::app::read_file(sandbox.path() / "hosts.json"), "plain");
    vault.lock();
    EXPECT_THROW((void)storage.read(), utils::exception::ErrorException);
    EXPECT_THROW(storage.write("lost"), utils::exception::ErrorException);
}
