/**
 * @file      test_engine_player.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the engine as a player : levels, and the moves it chooses.
 */

#include <gtest/gtest.h>

#include "server/core/engine_player.h"
#include "server/core/room.h"

namespace test
{
    using namespace server::core;
    using namespace engine;
    using namespace std::chrono_literals;

    TEST(EnginePlayerTest, Levels)
    {
        for (EngineLevel level : {EngineLevel::EASY, EngineLevel::MEDIUM, EngineLevel::HARD})
        {
            EXPECT_EQ(parseEngineLevel(toString(level)), level);
        }
        EXPECT_FALSE(parseEngineLevel("grandmaster").has_value());
        EXPECT_EQ(engineName(EngineLevel::MEDIUM), "Engine (Medium)");

        // Stronger levels search longer
        EXPECT_EQ(limitsFor(EngineLevel::EASY).depth, 2);
        EXPECT_LT(limitsFor(EngineLevel::MEDIUM).time, limitsFor(EngineLevel::HARD).time);
        EXPECT_GT(randomMoveProbability(EngineLevel::EASY), 0.0);
        EXPECT_EQ(randomMoveProbability(EngineLevel::HARD), 0.0);
    }

    TEST(EnginePlayerTest, ChoosesLegalMovesAtEveryLevel)
    {
        search::Searcher searcher(1);
        std::mt19937 random(42);

        for (EngineLevel level : {EngineLevel::EASY, EngineLevel::MEDIUM})
        {
            game::Game game;
            // A few moves of the engine against itself : always legal
            for (int ply = 0; ply < 6; ply++)
            {
                std::optional<game::Move> move = chooseEngineMove(searcher, game, level, random);
                ASSERT_TRUE(move.has_value());
                ASSERT_TRUE(game.playMove(move.value()).has_value()) << move->toUci();
            }
        }
    }

    TEST(EnginePlayerTest, FindsTheMateWithoutRandomness)
    {
        search::Searcher searcher(1);
        std::mt19937 random(7);
        game::Game game("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");

        EXPECT_EQ(chooseEngineMove(searcher, game, EngineLevel::MEDIUM, random)->toUci(), "a1a8");
    }

    TEST(EnginePlayerTest, EasyLevelSometimesPlaysRandomMoves)
    {
        search::Searcher searcher(1);
        std::mt19937 random(1);
        game::Game game("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");

        int mates = 0;
        for (int i = 0; i < 50; i++)
        {
            mates += chooseEngineMove(searcher, game, EngineLevel::EASY, random)->toUci() == "a1a8";
        }

        EXPECT_GT(mates, 25); // Usually finds it
        EXPECT_LT(mates, 50); // But not always
    }

    TEST(EnginePlayerTest, NoMoveWhenTheGameIsOver)
    {
        search::Searcher searcher(1);
        std::mt19937 random(1);
        game::Game game("R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1");

        EXPECT_FALSE(chooseEngineMove(searcher, game, EngineLevel::EASY, random).has_value());
    }

    TEST(EnginePlayerTest, StopsWhenAsked)
    {
        search::Searcher searcher(1);
        std::mt19937 random(1);
        std::atomic<bool> stop = true;

        const auto start = std::chrono::steady_clock::now();
        EXPECT_TRUE(chooseEngineMove(searcher, game::Game{}, EngineLevel::HARD, random, &stop).has_value());
        EXPECT_LT(std::chrono::steady_clock::now() - start, 500ms);
    }

    TEST(EnginePlayerTest, RoomWithTheEngine)
    {
        Room room{"ABCDEF"};
        ASSERT_TRUE(room.takeSeat("alice", core::Color::BLACK).has_value());
        ASSERT_TRUE(room.seatEngine(core::Color::WHITE, EngineLevel::HARD).has_value());

        EXPECT_EQ(room.getPhase(), RoomPhase::PLAYING);
        EXPECT_EQ(room.getEngineColor(), core::Color::WHITE);
        EXPECT_EQ(room.getEngineLevel(), EngineLevel::HARD);
        EXPECT_TRUE(room.isEngineToMove());

        ASSERT_TRUE(room.playMove(ENGINE_TOKEN, "e2e4").has_value());
        EXPECT_FALSE(room.isEngineToMove());

        // A human game has no engine
        Room human{"GHJKMN"};
        EXPECT_FALSE(human.getEngineColor().has_value());
        EXPECT_FALSE(human.isEngineToMove());
    }

} // namespace test
