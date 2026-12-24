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
##  @file DaemonPty.cpp

File Description:
##  A session of a daemon as a terminal, over a fake link
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/DaemonPty.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <chrono>
#include <thread>
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <deque>

namespace {

// What the test sees of a link, kept after the terminal dropped it
struct Wire {
    std::vector<x::app::Value> sent;
    std::deque<xtty::session::Frame> waiting;
    std::string typed;
    bool gone = false;
};

class FakeLink final: public xtty::session::ILink {
    private:
        std::shared_ptr<Wire> _wire;

    public:
        explicit FakeLink(std::shared_ptr<Wire> wire): _wire{std::move(wire)} { /* Nothing */ };

        void send(const x::app::Value& message) override {this->_wire->sent.push_back(message);};
        void sendData(std::string_view bytes) override   {this->_wire->typed += bytes;};
        _nodiscard bool closed(void) const override      {return this->_wire->gone && this->_wire->waiting.empty();};

        _nodiscard std::optional<xtty::session::Frame> receive(const std::chrono::milliseconds) override
        {
            if (this->_wire->waiting.empty()) return std::nullopt;

            xtty::session::Frame frame = this->_wire->waiting.front();

            this->_wire->waiting.pop_front();
            return frame;
        }
};

void answer(Wire& wire, const std::string& text)
{
    wire.waiting.push_back({xtty::session::FrameType::Control, text});
}

xtty::session::LinkOpener opener(const std::shared_ptr<Wire>& wire)
{
    return [wire](void) -> std::unique_ptr<xtty::session::ILink> {return std::make_unique<FakeLink>(wire);};
}

x::term::PtyOptions size_of(const int cols, const int rows)
{
    x::term::PtyOptions options;

    options.size = {cols, rows};
    return options;
}

// Another thread than the reader: the keys of the user
void type(xtty::session::DaemonPty& pty, const std::string& keys)
{
    std::jthread([&pty, &keys](void) {pty.write(keys);});
}

} // namespace

TEST(DaemonPty, AttachesThenCarriesBothWaysAndDetaches)
{
    const std::shared_ptr<Wire> wire = std::make_shared<Wire>();
    xtty::session::DaemonPty pty(opener(wire), "main");
    std::array<char, 64> out{};

    answer(*wire, R"({"t":"attached"})");
    pty.start(size_of(100, 30));
    ASSERT_EQ(wire->sent.size(), 1U);
    EXPECT_EQ(wire->sent.front().value("t", ""), "attach");
    EXPECT_EQ(wire->sent.front().value("name", ""), "main");
    wire->waiting.push_back({xtty::session::FrameType::Data, "hello"});
    EXPECT_EQ(pty.read(out, std::chrono::milliseconds(1)), 5U);
    EXPECT_EQ(std::string(out.data(), 5), "hello");
    type(pty, "ls\n");
    EXPECT_EQ(wire->typed, "ls\n");
    pty.terminate();
    EXPECT_EQ(wire->sent.back().value("t", ""), "detach");
}

TEST(DaemonPty, DropsWhatTheReadingThreadWrites)
{
    const std::shared_ptr<Wire> wire = std::make_shared<Wire>();
    xtty::session::DaemonPty pty(opener(wire), "main");
    std::array<char, 8> out{};

    answer(*wire, R"({"t":"attached"})");
    pty.start(size_of(80, 24));
    EXPECT_EQ(pty.read(out, std::chrono::milliseconds(1)), 0U);
    pty.write("\x1b[1;1R"); // xstyle: ignore LU-ANSI - test data: the sequence itself is checked
    EXPECT_EQ(wire->typed, "");
}

TEST(DaemonPty, EndsWithTheSessionOrTheLink)
{
    const std::shared_ptr<Wire> wire = std::make_shared<Wire>();
    xtty::session::DaemonPty pty(opener(wire), "main");
    std::array<char, 8> out{};

    answer(*wire, R"({"t":"attached"})");
    pty.start(size_of(80, 24));
    answer(*wire, R"({"t":"exit","code":3})");
    EXPECT_EQ(pty.read(out, std::chrono::milliseconds(1)), x::term::IPty::CLOSED);
    EXPECT_EQ(pty.exitCode(), 3);

    const std::shared_ptr<Wire> cut = std::make_shared<Wire>();
    xtty::session::DaemonPty lost(opener(cut), "main");

    answer(*cut, R"({"t":"attached"})");
    lost.start(size_of(80, 24));
    cut->gone = true;
    EXPECT_EQ(lost.read(out, std::chrono::milliseconds(1)), x::term::IPty::CLOSED);
}

TEST(DaemonPty, SaysWhyItCannotStart)
{
    const std::shared_ptr<Wire> wire = std::make_shared<Wire>();
    xtty::session::DaemonPty refused(opener(wire), "main");
    xtty::session::DaemonPty unreachable([](void) -> std::unique_ptr<xtty::session::ILink> {return nullptr;}, "main");

    answer(*wire, R"({"t":"error","message":"too many sessions"})");
    EXPECT_THROW(refused.start(size_of(80, 24)), utils::exception::ErrorException);
    EXPECT_THROW(unreachable.start(size_of(80, 24)), utils::exception::ErrorException);
}
