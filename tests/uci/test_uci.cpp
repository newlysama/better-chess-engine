/**
 * @file      test_uci.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the UCI protocol : command parsing, time management, and the engine's answers.
 */

#include <format>
#include <gtest/gtest.h>
#include <sstream>
#include <thread>

#include "uci/uci_engine.h"

namespace test
{
    using namespace engine;
    using namespace uci;
    using namespace std::chrono_literals;

    const std::string START_FEN{core::START_FEN};

    /**
     * @brief Split some text into words.
     */
    std::vector<std::string> words(const std::string& text)
    {
        std::vector<std::string> result;
        std::istringstream iss(text);
        for (std::string word; iss >> word;)
            result.push_back(word);
        return result;
    }

    /**
     * @brief The lines of an output.
     */
    std::vector<std::string> lines(const std::ostringstream& out)
    {
        std::vector<std::string> result;
        std::istringstream iss(out.str());
        for (std::string line; std::getline(iss, line);)
            result.push_back(line);
        return result;
    }

    // ---------------------------------------------------------------------
    // 1. GO
    // ---------------------------------------------------------------------

    TEST(UciGoTest, ParsesEveryParameter)
    {
        auto params = parseGo(words("wtime 60000 btime 55000 winc 1000 binc 500 movestogo 20 depth 12 nodes 5000"));
        ASSERT_TRUE(params.has_value()) << params.error();
        EXPECT_EQ(params->time[core::Color::WHITE], 60000ms);
        EXPECT_EQ(params->time[core::Color::BLACK], 55000ms);
        EXPECT_EQ(params->increment[core::Color::WHITE], 1000ms);
        EXPECT_EQ(params->increment[core::Color::BLACK], 500ms);
        EXPECT_EQ(params->movesToGo, 20);
        EXPECT_EQ(params->depth, 12);
        EXPECT_EQ(params->nodes, 5000U);
        EXPECT_FALSE(params->infinite);

        EXPECT_TRUE(parseGo(words("infinite"))->infinite);
        EXPECT_EQ(parseGo(words("movetime 1500"))->moveTime, 1500ms);
    }

    TEST(UciGoTest, NegativeTimesCountAsZero)
    {
        EXPECT_EQ(parseGo(words("wtime -120"))->time[core::Color::WHITE], 0ms);
    }

    TEST(UciGoTest, IgnoresPonderAndSearchMoves)
    {
        auto params = parseGo(words("ponder movetime 100 searchmoves e2e4 d2d4"));
        ASSERT_TRUE(params.has_value());
        EXPECT_EQ(params->moveTime, 100ms);
    }

    TEST(UciGoTest, RejectsInvalidParameters)
    {
        EXPECT_FALSE(parseGo(words("depth")).has_value());
        EXPECT_FALSE(parseGo(words("depth ten")).has_value());
        EXPECT_FALSE(parseGo(words("wtime 12x")).has_value());
        EXPECT_FALSE(parseGo(words("fast")).has_value());
    }

    TEST(UciLimitsTest, MoveTimeKeepsAnOverhead)
    {
        auto limits = computeLimits(*parseGo(words("movetime 1000")), core::Color::WHITE);
        EXPECT_EQ(limits.time, 1000ms - MOVE_OVERHEAD);
    }

    TEST(UciLimitsTest, SharesTheClockBetweenTheRemainingMoves)
    {
        // 60 s for 30 moves + 3/4 of the increment
        auto white = computeLimits(*parseGo(words("wtime 60000 btime 1000 winc 2000")), core::Color::WHITE);
        EXPECT_EQ(white.softTime, 2000ms + 1500ms);
        EXPECT_EQ(white.time, 3 * (2000ms + 1500ms));

        // Black's own clock, and the moves to go
        auto black = computeLimits(*parseGo(words("wtime 60000 btime 10000 movestogo 5")), core::Color::BLACK);
        EXPECT_EQ(black.softTime, 2000ms);
        EXPECT_EQ(black.time, 6000ms);

        // The last move before the time control : the hard limit is the clock
        auto last = computeLimits(*parseGo(words("wtime 1000 movestogo 1")), core::Color::WHITE);
        EXPECT_EQ(last.time, 1000ms - MOVE_OVERHEAD);
        EXPECT_EQ(last.softTime, last.time);
    }

    TEST(UciLimitsTest, NeverMoreThanTheRemainingTime)
    {
        auto limits = computeLimits(*parseGo(words("wtime 100 winc 5000")), core::Color::WHITE);
        EXPECT_EQ(limits.time, 100ms - MOVE_OVERHEAD);
        EXPECT_EQ(limits.softTime, limits.time);

        auto flagging = computeLimits(*parseGo(words("wtime 5")), core::Color::WHITE);
        EXPECT_EQ(flagging.time, 1ms);
    }

    TEST(UciLimitsTest, DepthNodesAndInfinite)
    {
        auto limits = computeLimits(*parseGo(words("depth 7 nodes 1000")), core::Color::WHITE);
        EXPECT_EQ(limits.depth, 7);
        EXPECT_EQ(limits.nodes, 1000U);
        EXPECT_EQ(limits.time, 0ms);

        auto infinite = computeLimits(*parseGo(words("infinite wtime 1000")), core::Color::WHITE);
        EXPECT_EQ(infinite.time, 0ms);
    }

    // ---------------------------------------------------------------------
    // 2. POSITION
    // ---------------------------------------------------------------------

    TEST(UciPositionTest, StartPositionAndMoves)
    {
        auto game = parsePosition(words("startpos moves e2e4 c7c5 g1f3"));
        ASSERT_TRUE(game.has_value()) << game.error();
        EXPECT_EQ(game->toFen(), "rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");
        EXPECT_EQ(game->getHistory().size(), 3U);

        EXPECT_EQ(parsePosition(words("startpos"))->toFen(), START_FEN);
    }

    TEST(UciPositionTest, FenAndMoves)
    {
        auto game = parsePosition(words("fen 4k3/P7/8/8/8/8/8/4K3 w - - 0 1 moves a7a8q"));
        ASSERT_TRUE(game.has_value()) << game.error();
        EXPECT_EQ(game->toFen(), "Q3k3/8/8/8/8/8/8/4K3 b - - 0 1");
    }

    TEST(UciPositionTest, FenWithoutMoveCounters)
    {
        auto game = parsePosition(words("fen 4k3/8/8/8/8/8/8/4K2R w K -"));
        ASSERT_TRUE(game.has_value()) << game.error();
        EXPECT_EQ(game->toFen(), "4k3/8/8/8/8/8/8/4K2R w K - 0 1");
    }

    TEST(UciPositionTest, RejectsInvalidPositions)
    {
        EXPECT_FALSE(parsePosition(words("")).has_value());
        EXPECT_FALSE(parsePosition(words("middlegame")).has_value());
        EXPECT_FALSE(parsePosition(words("fen 8/8/8 w")).has_value());
        EXPECT_FALSE(parsePosition(words("fen 8/8/8/8/8/8/8/8 w - - 0 1")).has_value()); // No king
        EXPECT_FALSE(parsePosition(words("startpos e2e4")).has_value());                 // "moves" missing
        EXPECT_FALSE(parsePosition(words("startpos moves e2e5")).has_value());           // Illegal
    }

    // ---------------------------------------------------------------------
    // 3. INFO
    // ---------------------------------------------------------------------

    TEST(UciInfoTest, FormatsCentipawnsAndMates)
    {
        search::SearchResult result;
        result.depth = 5;
        result.score = 34;
        result.nodes = 20000;
        result.elapsed = 10ms;
        result.pv = {game::Move(12, 28, core::MoveType::DOUBLE_PUSH, core::Piece::PAWN)};
        EXPECT_EQ(formatInfo(result), "info depth 5 score cp 34 nodes 20000 nps 2000000 time 10 pv e2e4");

        result.score = search::MATE - 3; // Mates in 2 moves
        EXPECT_NE(formatInfo(result).find("score mate 2 "), std::string::npos);

        result.score = -(search::MATE - 2); // Mated in 1 move
        EXPECT_NE(formatInfo(result).find("score mate -1 "), std::string::npos);
    }

    // ---------------------------------------------------------------------
    // 4. ENGINE
    // ---------------------------------------------------------------------

    TEST(UciEngineTest, Handshake)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("uci");
        engine.handle("isready");

        auto output = lines(out);
        ASSERT_GE(output.size(), 4U);
        EXPECT_EQ(output[0], std::format("id name Better Chess Engine {}", ENGINE_VERSION));
        EXPECT_EQ(output[1], "id author Thibault Thomas");
        EXPECT_EQ(output[output.size() - 2], "uciok");
        EXPECT_EQ(output.back(), "readyok");
    }

    TEST(UciEngineTest, SearchesThePositionAndSendsTheBestMove)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position fen 6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");
        engine.handle("go depth 3");
        engine.wait();

        auto output = lines(out);
        ASSERT_FALSE(output.empty());
        EXPECT_EQ(output.front().rfind("info depth 1 score mate 1", 0), 0U) << output.front();
        EXPECT_EQ(output.back(), "bestmove a1a8");
    }

    TEST(UciEngineTest, SendsNoMoveWhenTheGameIsOver)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position fen R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1");
        engine.handle("go depth 2");
        engine.wait();

        EXPECT_EQ(lines(out).back(), "bestmove 0000");
    }

    TEST(UciEngineTest, SearchesAgainAfterABestMove)
    {
        // A game : one "go" per move, on the same engine
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position startpos");
        engine.handle("go depth 2");
        engine.wait();
        engine.handle("position startpos moves e2e4 e7e5");
        engine.handle("go depth 2");
        engine.wait();

        auto output = lines(out);
        EXPECT_EQ(std::count_if(output.begin(), output.end(),
                                [](const std::string& line) { return line.rfind("bestmove ", 0) == 0; }),
                  2);
        EXPECT_EQ(std::find(output.begin(), output.end(), "info string A search is already running"), output.end());
    }

    TEST(UciEngineTest, RefusesASecondSearchWhileSearching)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("go infinite");
        engine.handle("go depth 1");
        engine.handle("stop");
        engine.wait();

        auto output = lines(out);
        EXPECT_NE(std::find(output.begin(), output.end(), "info string A search is already running"), output.end());
    }

    TEST(UciEngineTest, InfiniteSearchWaitsForStop)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position startpos");
        engine.handle("go infinite");
        std::this_thread::sleep_for(200ms);
        engine.handle("isready");
        engine.handle("stop");
        engine.wait();

        auto output = lines(out);
        EXPECT_NE(std::find(output.begin(), output.end(), "readyok"), output.end());
        EXPECT_EQ(output.back().rfind("bestmove ", 0), 0U) << output.back();
    }

    TEST(UciEngineTest, StopRightAfterGoIsNotLost)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("go infinite");
        engine.handle("stop");

        const auto start = std::chrono::steady_clock::now();
        engine.wait();
        EXPECT_LT(std::chrono::steady_clock::now() - start, 1s);
        EXPECT_EQ(lines(out).back().rfind("bestmove ", 0), 0U);
    }

    TEST(UciEngineTest, RunStopsAtQuit)
    {
        std::istringstream in("uci\nposition startpos moves e2e4\ngo depth 2\nquit\nisready\n");
        std::ostringstream out;
        UciEngine engine(out);
        engine.run(in);

        auto output = lines(out);
        EXPECT_EQ(output.back().rfind("bestmove ", 0), 0U);
        // Nothing is read after "quit"
        EXPECT_EQ(std::find(output.begin(), output.end(), "readyok"), output.end());
    }

    TEST(UciEngineTest, ReportsErrorsAsInfoStrings)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position startpos moves e2e5");
        engine.handle("go sideways");
        engine.handle("fly");
        engine.handle("setoption name Threads value 4");

        auto output = lines(out);
        ASSERT_EQ(output.size(), 4U);
        for (const std::string& line : output)
        {
            EXPECT_EQ(line.rfind("info string ", 0), 0U) << line;
        }
        EXPECT_EQ(output[2], "info string Unknown command: fly");
    }

    TEST(UciEngineTest, KeepsThePreviousPositionOnError)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("position startpos moves e2e4");
        engine.handle("position fen nonsense");
        engine.handle("d");

        EXPECT_EQ(lines(out).back(), "info string fen rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
    }

    TEST(UciEngineTest, HashOptionAndNewGame)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("setoption name Hash value 8");
        engine.handle("ucinewgame");
        engine.handle("position startpos");
        engine.handle("go depth 3");
        engine.wait();

        EXPECT_EQ(lines(out).back().rfind("bestmove ", 0), 0U);
    }

    TEST(UciEngineTest, LevelOption)
    {
        std::ostringstream out;
        UciEngine engine(out);
        engine.handle("setoption name Level value grandmaster");
        EXPECT_EQ(lines(out).back(), "info string Invalid level: grandmaster");

        // Hard never plays a random move : it finds the mate
        engine.handle("setoption name Level value hard");
        engine.handle("position fen 6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");
        engine.handle("go wtime 1000 btime 1000");
        engine.wait();
        EXPECT_EQ(lines(out).back(), "bestmove a1a8");

        // Back to full strength : the search sends its info lines again
        engine.handle("setoption name Level value none");
        engine.handle("position startpos");
        engine.handle("go depth 2");
        engine.wait();
        auto output = lines(out);
        EXPECT_EQ(output[output.size() - 2].rfind("info depth 2", 0), 0U) << output[output.size() - 2];
    }

} // namespace test
