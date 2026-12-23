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
##  @file sftp.cpp

File Description:
##  Batches given to sftp, listing read back, actions of the browser
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/transfer/Browser.hpp"
#include "xtty/core/transfer/sftp.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr const char* LISTING =
    "drwxr-xr-x    2 1000     1000         4096 Dec 23 10:00 .\n"
    "drwxr-xr-x    4 0        0            4096 Dec 23 10:00 ..\n"
    "-rw-r--r--    1 1000     1000           12 Dec 23 10:01 a file.txt\n"
    "drwxr-xr-x    2 1000     1000         4096 Jan  1  2025 zeta\n";

// Answers every batch, keeps what it was given
struct Fake {
    std::shared_ptr<std::vector<std::string>> batches = std::make_shared<std::vector<std::string>>();
    int code = 0;
    std::string output = LISTING;

    xtty::transfer::SftpRunner runner(void) const
    {
        return [batches = this->batches, code = this->code, output = this->output](const std::vector<std::string>&, const std::string& batch, const std::stop_token&) {
            batches->push_back(batch);
            x::app::CommandResult result;
            result.code = code;
            result.output = batch.starts_with("@pwd") ? "Remote working directory: /home/demo\n" : output;
            return result;
        };
    }
};

} // namespace

TEST(Sftp, ReadsAListingFoldersFirst)
{
    const std::vector<xtty::transfer::RemoteFile> files = xtty::transfer::parse_listing(LISTING);

    ASSERT_EQ(files.size(), 2U);
    EXPECT_EQ(files.front().name, "zeta");
    EXPECT_TRUE(files.front().folder());
    EXPECT_EQ(files.back().name, "a file.txt");
    EXPECT_EQ(files.back().size, 12U);
    EXPECT_TRUE(xtty::transfer::parse_listing("Connected to host\nsftp> ls\n").empty());
}

TEST(Sftp, QuotesAPathAsOneWord)
{
    EXPECT_EQ(xtty::transfer::sftp_quote("a b"), "\"a b\"");
    EXPECT_EQ(xtty::transfer::sftp_quote("a\"b\\c"), "\"a\\\"b\\\\c\"");
    EXPECT_FALSE(xtty::transfer::sftp_quote("a\nrm x").has_value());
}

TEST(Sftp, WalksRemotePaths)
{
    EXPECT_EQ(xtty::transfer::join_remote("/srv", "www"), "/srv/www");
    EXPECT_EQ(xtty::transfer::join_remote("/", "srv"), "/srv");
    EXPECT_EQ(xtty::transfer::join_remote("/srv", "/etc"), "/etc");
    EXPECT_EQ(xtty::transfer::parent_remote("/srv/www/"), "/srv");
    EXPECT_EQ(xtty::transfer::parent_remote("/"), "/");
    EXPECT_EQ(xtty::transfer::remote_name("/srv/www/"), "www");
}

TEST(Sftp, BuildsBatchesWithoutLettingAPathAddACommand)
{
    const Fake fake;
    const xtty::transfer::Sftp sftp({}, fake.runner());

    sftp.rename("old name", "new");
    ASSERT_EQ(fake.batches->size(), 1U);
    EXPECT_EQ(fake.batches->back(), "@rename \"old name\" \"new\"\n");
    EXPECT_ANY_THROW(sftp.makeFolder("a\n!sh"));
    EXPECT_ANY_THROW(sftp.put("/nonexistent/xtty-test", "."));
    EXPECT_EQ(fake.batches->size(), 1U);
}

TEST(Sftp, ThrowsWhatSftpSaid)
{
    Fake fake;

    fake.code = 1;
    fake.output = "sftp> cd x\nPermission denied\n";

    const xtty::transfer::Sftp sftp({}, fake.runner());

    try {
        sftp.remove("x", false);
        FAIL();
    } catch (const utils::exception::IException& error) {
        EXPECT_NE(std::string(error.what()).find("Permission denied"), std::string::npos);
    }
}

TEST(Browser, OpensTheFirstFolderThenEnters)
{
    const Fake fake;
    xtty::transfer::Browser browser({}, fake.runner());

    ASSERT_TRUE(browser.open());
    browser.wait();
    EXPECT_EQ(browser.state().folder, "/home/demo");
    EXPECT_EQ(browser.state().files.size(), 2U);

    ASSERT_TRUE(browser.open("zeta"));
    browser.wait();
    EXPECT_EQ(browser.state().folder, "/home/demo/zeta");
    ASSERT_TRUE(browser.up());
    browser.wait();
    EXPECT_EQ(browser.state().folder, "/home/demo");
    EXPECT_FALSE(browser.state().busy);
}

TEST(Browser, KeepsTheViewOnAFailedAction)
{
    Fake fake;

    fake.code = 1;
    xtty::transfer::Browser browser({}, fake.runner());

    ASSERT_TRUE(browser.open());
    browser.wait();
    EXPECT_TRUE(browser.state().failed);
    EXPECT_TRUE(browser.state().files.empty());
    EXPECT_FALSE(browser.state().message.empty());
}

TEST(Browser, RefusesANameOfTheServerWhichIsAPath)
{
    const Fake fake;
    xtty::transfer::Browser browser({}, fake.runner());
    xtty::transfer::RemoteFile file;

    file.name = "..";
    ASSERT_TRUE(browser.download(file, std::filesystem::temp_directory_path() / "xtty-test-download"));
    browser.wait();
    EXPECT_TRUE(browser.state().failed);
    EXPECT_TRUE(fake.batches->empty());
}
