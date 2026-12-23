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
##  @file record.cpp

File Description:
##  Recordings: what a tape writes, what is read back, what is removed
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xtty/core/session/record.hpp"
#include <x/testkit/term/FakePty.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <memory>
#include <thread>
#include <string>

namespace {

// A started session on a fake terminal, and the terminal
std::shared_ptr<x::term::Session> session_on(x::testkit::FakePty*& pty)
{
    std::unique_ptr<x::testkit::FakePty> fake = std::make_unique<x::testkit::FakePty>();
    pty = fake.get();
    std::shared_ptr<x::term::Session> session = std::make_shared<x::term::Session>(std::move(fake));

    session->start(x::term::PtyOptions{});
    return session;
}

std::string shown(const xtty::session::Cast& cast)
{
    std::string text;

    for (const xtty::session::CastEvent& event: cast.events)
        if (event.kind == 'o') text += event.data;
    return text;
}

void put(const std::filesystem::path& file, const std::string& content)
{
    std::ofstream stream(file, std::ios::binary);
    stream << content;
}

} // namespace

TEST(RecordTest, CutsOnAWholeCharacter)
{
    EXPECT_EQ(xtty::session::whole_utf8(""), 0U);
    EXPECT_EQ(xtty::session::whole_utf8("ab"), 2U);
    EXPECT_EQ(xtty::session::whole_utf8("a\xc3\xa9"), 3U);
    EXPECT_EQ(xtty::session::whole_utf8("a\xc3"), 1U);
    EXPECT_EQ(xtty::session::whole_utf8("a\xe2\x96"), 1U);
}

TEST(RecordTest, WritesWhatTheSessionShows)
{
    const x::testkit::Sandbox sandbox;
    x::testkit::FakePty* pty = nullptr;
    const std::shared_ptr<x::term::Session> session = session_on(pty);
    const std::filesystem::path file = sandbox.path("recordings/main.cast");
    xtty::session::Tape tape(session, file, "main");

    pty->produce("hello");
    for (int i = 0; i < 400; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        tape.pull();
        if (shown(xtty::session::load_cast(file)).find("hello") != std::string::npos) break;
    }

    const xtty::session::Cast cast = xtty::session::load_cast(file);
    EXPECT_EQ(cast.title, "main");
    EXPECT_NE(shown(cast).find("hello"), std::string::npos);
    EXPECT_FALSE(tape.failed());
}

TEST(RecordTest, KeepsAFileAlreadyThere)
{
    const x::testkit::Sandbox sandbox;
    x::testkit::FakePty* pty = nullptr;
    const std::shared_ptr<x::term::Session> session = session_on(pty);

    put(sandbox.path("kept.cast"), "mine");
    EXPECT_THROW(xtty::session::Tape(session, sandbox.path("kept.cast"), "main"), utils::exception::ErrorException);
}

TEST(RecordTest, ReadsBackAndLeavesOutACutLine)
{
    const x::testkit::Sandbox sandbox;

    put(sandbox.path("a.cast"), "{\"version\": 2, \"width\": 100, \"height\": 30, \"title\": \"t\"}\n"
        "[0.5, \"o\", \"one\"]\n[1.0, \"r\", \"90x20\"]\n[1.5, \"i\", \"typed\"]\n[2.0, \"o\", \"cu");

    const xtty::session::Cast cast = xtty::session::load_cast(sandbox.path("a.cast"));
    EXPECT_EQ(cast.cols, 100);
    EXPECT_EQ(cast.rows, 30);
    ASSERT_EQ(cast.events.size(), 2U);
    EXPECT_EQ(cast.events.back().kind, 'r');
}

TEST(RecordTest, RefusesWhatIsNotARecording)
{
    const x::testkit::Sandbox sandbox;

    put(sandbox.path("empty.cast"), "");
    put(sandbox.path("other.cast"), "{\"version\": 1}\n");
    EXPECT_THROW((void)xtty::session::load_cast(sandbox.path("none.cast")), utils::exception::ErrorException);
    EXPECT_THROW((void)xtty::session::load_cast(sandbox.path("empty.cast")), utils::exception::ErrorException);
    EXPECT_THROW((void)xtty::session::load_cast(sandbox.path("other.cast")), utils::exception::ErrorException);
}

TEST(RecordTest, NeverNamesAFileTwice)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path first = xtty::session::cast_file(sandbox.path(), "main");

    put(first, "x");

    const std::filesystem::path second = xtty::session::cast_file(sandbox.path(), "main");
    EXPECT_NE(first, second);
    EXPECT_EQ(second.extension(), ".cast");
}

TEST(RecordTest, RemovesOnlyTheOldRecordings)
{
    const x::testkit::Sandbox sandbox;
    const std::filesystem::file_time_type now = std::filesystem::file_time_type::clock::now();

    put(sandbox.path("old.cast"), "x");
    put(sandbox.path("new.cast"), "x");
    put(sandbox.path("notes.txt"), "x");
    std::filesystem::last_write_time(sandbox.path("old.cast"), now - std::chrono::days(20));
    std::filesystem::last_write_time(sandbox.path("notes.txt"), now - std::chrono::days(20));
    EXPECT_EQ(xtty::session::prune_casts(sandbox.path(), 14, now), 1U);
    EXPECT_FALSE(std::filesystem::exists(sandbox.path("old.cast")));
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("new.cast")));
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("notes.txt")));
    EXPECT_EQ(xtty::session::prune_casts(sandbox.path("none"), 14, now), 0U);
}
