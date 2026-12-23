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
##  @file predict.cpp

File Description:
##  What is guessed before the echo, and what never is
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xtty/core/session/predict.hpp"
#include <gtest/gtest.h>
#include <chrono>

static constexpr std::chrono::milliseconds SLOW_ECHO{100};
static constexpr std::chrono::milliseconds FAST_ECHO{5};

// A screen and a predictor, on a clock of the test
struct Link {
    x::term::Vt screen{x::term::Size{20, 4}};
    xtty::session::Predictor predictor;
    std::chrono::steady_clock::time_point now{};

    explicit Link(const xtty::session::Prediction mode = xtty::session::Prediction::Always): predictor{mode} { /* Nothing */ };

    void type(std::string_view text) {this->predictor.typed(text, this->screen, this->now);};

    void echo(std::string_view text, const std::chrono::milliseconds after = SLOW_ECHO)
    {
        this->now += after;
        this->screen.feed(text);
        this->predictor.update(this->screen, this->now);
    }
};

TEST(PredictorTest, ShowsNothingBeforeAFirstEcho)
{
    Link link;

    link.type("l");
    EXPECT_TRUE(link.predictor.shown().empty());
    link.echo("l");
    link.type("s");
    ASSERT_EQ(link.predictor.shown().size(), 1U);
    EXPECT_EQ(link.predictor.shown()[0].at, (x::term::Point{1, 0}));
    EXPECT_EQ(link.predictor.shown()[0].ch, U's');
    EXPECT_EQ(link.predictor.cursor(), (x::term::Point{2, 0}));
}

TEST(PredictorTest, NeverShowsWhatIsNotEchoed)
{
    Link link;

    link.screen.feed("Password: ");
    link.type("s");
    link.type("e");
    EXPECT_TRUE(link.predictor.shown().empty());
    link.echo("", std::chrono::milliseconds(2000));
    EXPECT_FALSE(link.predictor.pending());
}

TEST(PredictorTest, GuessesOnlyOnASlowLinkByItself)
{
    Link slow(xtty::session::Prediction::Auto);
    Link fast(xtty::session::Prediction::Auto);

    slow.type("a");
    slow.echo("a");
    slow.type("b");
    EXPECT_EQ(slow.predictor.shown().size(), 1U);
    fast.type("a");
    fast.echo("a", FAST_ECHO);
    fast.type("b");
    EXPECT_TRUE(fast.predictor.shown().empty());
}

TEST(PredictorTest, StartsOverOnAKeyThatIsNotACharacter)
{
    Link link;

    link.type("a");
    link.echo("a");
    link.type("b");
    link.type("\r");
    EXPECT_FALSE(link.predictor.pending());
    link.type("c");
    EXPECT_TRUE(link.predictor.shown().empty());
}

TEST(PredictorTest, DropsGuessesTheFarSideDoesNotFollow)
{
    Link link;

    link.type("a");
    link.echo("a");
    link.type("b");
    link.echo("z");
    EXPECT_FALSE(link.predictor.pending());
}

TEST(PredictorTest, TakesAGuessBack)
{
    Link link;

    link.type("a");
    link.echo("a");
    link.type("b");
    link.type("c");
    link.type("\x7f");
    ASSERT_EQ(link.predictor.shown().size(), 1U);
    EXPECT_EQ(link.predictor.shown()[0].ch, U'b');
}

TEST(PredictorTest, GuessesNothingInAFullScreenProgram)
{
    Link link;

    link.screen.feed("\x1b[?1049h"); // xstyle: ignore LU-ANSI - what the program sends
    link.type("j");
    EXPECT_FALSE(link.predictor.pending());
}

TEST(PredictorTest, LeavesTheWrapToTheFarSide)
{
    Link link;

    link.screen.feed("0123456789012345678");
    link.type("x");
    EXPECT_FALSE(link.predictor.pending());
}

TEST(PredictorTest, ReadsTheSetting)
{
    EXPECT_EQ(xtty::session::prediction_of("always"), xtty::session::Prediction::Always);
    EXPECT_EQ(xtty::session::prediction_of("never"), xtty::session::Prediction::Never);
    EXPECT_EQ(xtty::session::prediction_of("auto"), xtty::session::Prediction::Auto);
}
