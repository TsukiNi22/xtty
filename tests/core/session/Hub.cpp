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
##  @file Hub.cpp

File Description:
##  Sessions and rights of the hub, on a fake terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/Hub.hpp"
#include <x/testkit/term/FakePty.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <functional>
#include <filesystem>
#include <algorithm>
#include <optional>
#include <chrono>
#include <thread>
#include <memory>
#include <string>
#include <vector>

namespace {

class Peer final: public xtty::session::IPeer {
    public:
        std::vector<x::app::Value> messages;
        std::string shown;
        std::string ended; // why it was sent away
        bool full = false;

        void control(const x::app::Value& message) override {this->messages.push_back(message);};
        void output(std::string_view bytes) override        {this->shown += bytes;};
        _nodiscard bool congested(void) const override      {return this->full;};
        _nodiscard std::string last(void) const             {return this->messages.empty() ? "" : this->messages.back().value("t", "");};
        void end(const std::string& reason) override        {this->ended = reason;};
        _nodiscard bool got(const std::string& kind) const
        {
            return std::any_of(this->messages.begin(), this->messages.end(), [&kind](const x::app::Value& message) {return message.value("t", "") == kind;});
        };
};

class HubTest: public testing::Test {
    protected:
        std::vector<x::testkit::FakePty*> _started;
        xtty::session::Hub _hub{
            [this](void) {
                std::unique_ptr<x::testkit::FakePty> pty = std::make_unique<x::testkit::FakePty>();
                this->_started.push_back(pty.get());
                return pty;
            },
            [](void) {}};

        // Pumps until the condition holds: the output is read by the thread of the session
        template<typename Fn>
        bool until(Fn condition)
        {
            for (int i = 0; i < 400 && !condition(); ++i) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                this->_hub.pump();
            }
            return condition();
        }
};

x::app::Value attach(const std::string& name, const bool create)
{
    return {{"t", "attach"}, {"name", name}, {"create", create}, {"cols", 90}, {"rows", 30}};
}

} // namespace

TEST_F(HubTest, CreatesASessionAndSendsItsOutput)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);

    this->_hub.handle(id, attach("main", true));
    ASSERT_EQ(this->_started.size(), 1U);
    EXPECT_EQ(peer->last(), "attached");
    EXPECT_EQ(this->_started.front()->options()->environment.at("XTTY_SESSION"), "main");
    this->_started.front()->produce("ready");
    EXPECT_TRUE(this->until([&peer](void) {return peer->shown.find("ready") != std::string::npos;}));
    this->_hub.input(id, "ls\n");
    EXPECT_EQ(this->_started.front()->written(), "ls\n");
    ASSERT_EQ(this->_hub.sessions().size(), 1U);
    EXPECT_EQ(this->_hub.sessions().front().clients, 1U);
}

TEST_F(HubTest, KeepsTheSessionWithoutAnyClient)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);

    this->_hub.handle(id, attach("main", true));
    this->_hub.remove(id);
    EXPECT_FALSE(this->_hub.idle());
    ASSERT_EQ(this->_hub.sessions().size(), 1U);
    EXPECT_EQ(this->_hub.sessions().front().clients, 0U);
}

TEST_F(HubTest, TellsTheMessagesOfAProgram)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);
    const std::function<bool(void)> told = [&peer](void) {
        return std::any_of(peer->messages.begin(), peer->messages.end(), [](const x::app::Value& message) {return message.value("t", "") == "notify";});
    };

    this->_hub.handle(id, attach("main", true));
    this->_started.front()->produce("\x1b]9;done\x07");
    EXPECT_TRUE(this->until(told));
}

TEST_F(HubTest, AWatcherCanNeitherTypeNorCreate)
{
    const std::shared_ptr<Peer> owner = std::make_shared<Peer>();
    const std::shared_ptr<Peer> watcher = std::make_shared<Peer>();
    const xtty::session::PeerId first = this->_hub.add(owner, xtty::session::Rights::Owner);
    const xtty::session::PeerId second = this->_hub.add(watcher, xtty::session::Rights::Watch, "main");

    this->_hub.handle(second, attach("main", true));
    EXPECT_EQ(watcher->last(), "error");
    EXPECT_TRUE(this->_started.empty());
    this->_hub.handle(first, attach("main", true));
    this->_hub.handle(second, attach("other", false));
    EXPECT_TRUE(watcher->got("attached"));
    EXPECT_EQ(watcher->last(), "size");
    this->_hub.input(second, "rm\n");
    EXPECT_EQ(this->_started.front()->written(), "");
    this->_hub.handle(second, {{"t", "kill"}, {"name", "main"}});
    EXPECT_FALSE(this->_started.front()->terminated());
}

TEST_F(HubTest, RefusesABadNameAndUnknownSessions)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);

    this->_hub.handle(id, attach("a b", true));
    EXPECT_EQ(peer->last(), "error");
    this->_hub.handle(id, attach("none", false));
    EXPECT_EQ(peer->last(), "error");
    this->_hub.handle(id, {{"t", "attach"}, {"name", "main"}, {"create", "yes"}});
    EXPECT_EQ(peer->last(), "error");
    EXPECT_TRUE(this->_started.empty());
}

TEST_F(HubTest, TellsTheEndOfTheProgramAndDropsTheSession)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(peer, xtty::session::Rights::Owner);

    this->_hub.handle(id, attach("main", true));
    this->_hub.handle(id, {{"t", "kill"}, {"name", "main"}});
    EXPECT_TRUE(this->until([&peer](void) {return peer->last() == "exit";}));
    EXPECT_TRUE(this->_hub.sessions().empty());
}

TEST_F(HubTest, OpensOneSessionToALink)
{
    const std::shared_ptr<Peer> owner = std::make_shared<Peer>();
    const std::shared_ptr<Peer> guest = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(owner, xtty::session::Rights::Owner);

    EXPECT_FALSE(this->_hub.share("main", false).has_value());
    this->_hub.handle(id, attach("main", true));

    const std::optional<xtty::session::Share> share = this->_hub.share("main", false);
    ASSERT_TRUE(share.has_value());
    EXPECT_FALSE(this->_hub.join(guest, "wrong", "address").has_value());

    const std::optional<xtty::session::Visit> visit = this->_hub.join(guest, share->token, "address");
    ASSERT_TRUE(visit.has_value());
    EXPECT_EQ(visit->session, "main");
    EXPECT_FALSE(visit->control);
    this->_hub.handle(visit->peer, attach("other", true));
    EXPECT_TRUE(guest->got("size"));
    EXPECT_TRUE(owner->got("viewers"));
    this->_hub.input(visit->peer, "rm\n");
    EXPECT_EQ(this->_started.front()->written(), "");
    ASSERT_EQ(this->_hub.shares().size(), 1U);
    EXPECT_EQ(this->_hub.shares()[0].value("viewers", 0), 1);

    EXPECT_TRUE(this->_hub.unshare("main"));
    EXPECT_FALSE(guest->ended.empty());
    EXPECT_FALSE(this->_hub.join(guest, share->token, "address").has_value());
    EXPECT_FALSE(this->_hub.unshare("main"));
}

TEST_F(HubTest, LetsALinkWithInputType)
{
    const std::shared_ptr<Peer> owner = std::make_shared<Peer>();
    const std::shared_ptr<Peer> guest = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(owner, xtty::session::Rights::Owner);

    this->_hub.handle(id, attach("main", true));

    const std::optional<xtty::session::Visit> visit = this->_hub.join(guest, this->_hub.share("main", true)->token, "address");
    ASSERT_TRUE(visit.has_value());
    this->_hub.handle(visit->peer, attach("main", false));
    this->_hub.input(visit->peer, "ls\n");
    EXPECT_EQ(this->_started.front()->written(), "ls\n");
    this->_hub.handle(visit->peer, {{"t", "kill"}, {"name", "main"}});
    EXPECT_FALSE(this->_started.front()->terminated());
}

TEST_F(HubTest, RecordsASessionUntilStopped)
{
    const x::testkit::Sandbox sandbox;
    const std::shared_ptr<Peer> owner = std::make_shared<Peer>();
    const xtty::session::PeerId id = this->_hub.add(owner, xtty::session::Rights::Owner);

    EXPECT_FALSE(this->_hub.record("main", sandbox.path("none.cast")));
    this->_hub.handle(id, attach("main", true));
    ASSERT_TRUE(this->_hub.record("main", sandbox.path("main.cast")));
    EXPECT_FALSE(this->_hub.record("main", sandbox.path("again.cast")));
    EXPECT_EQ(this->_hub.stopRecording("main"), sandbox.path("main.cast"));
    EXPECT_FALSE(this->_hub.stopRecording("main").has_value());
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("main.cast")));
}
