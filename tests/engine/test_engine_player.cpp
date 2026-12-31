/**
 * @file      test_engine_player.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the engine as a player : levels, and the moves it chooses.
 */

#include <gtest/gtest.h>

#include "engine/search/engine_player.h"

namespace test
{
    using namespace engine;
    using namespace engine::search;
    using namespace std::chrono_literals;

    TEST(EnginePlayerTest, Levels)
    {
        for (EngineLevel level : {EngineLevel::EASY, EngineLevel::MEDIUM, EngineLevel::HARD, EngineLevel::MAX})
        {
            EXPECT_EQ(parseEngineLevel(toString(level)), level);
        }
        EXPECT_FALSE(parseEngineLevel("grandmaster").has_value());
        EXPECT_EQ(engineName(EngineLevel::MEDIUM), "Engine (Medium)");
        EXPECT_EQ(engineName(EngineLevel::MAX), "Engine (Max)");

        // Stronger levels search deeper, and make fewer random moves
        EXPECT_LT(limitsFor(EngineLevel::EASY).depth, limitsFor(EngineLevel::MEDIUM).depth);
        EXPECT_GT(limitsFor(EngineLevel::HARD).nodes, 0U);
        EXPECT_EQ(limitsFor(EngineLevel::MAX).nodes, 0U);
        EXPECT_GT(randomMoveProbability(EngineLevel::EASY), randomMoveProbability(EngineLevel::MEDIUM));
        EXPECT_GT(randomMoveProbability(EngineLevel::MEDIUM), 0.0);
        EXPECT_EQ(randomMoveProbability(EngineLevel::HARD), 0.0);
        EXPECT_EQ(randomMoveProbability(EngineLevel::MAX), 0.0);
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

        EXPECT_EQ(chooseEngineMove(searcher, game, EngineLevel::HARD, random)->toUci(), "a1a8");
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

    TEST(EnginePlayerTest, ThinkingDelay)
    {
        std::mt19937 random(3);

        EXPECT_EQ(thinkingDelay(EngineLevel::MAX, 20, 0ms, random), 0ms);
        EXPECT_EQ(thinkingDelay(EngineLevel::EASY, 1, 0ms, random), 300ms);
        EXPECT_EQ(thinkingDelay(EngineLevel::MEDIUM, 20, 500ms, random), 500ms);

        for (int i = 0; i < 100; i++)
        {
            const std::chrono::milliseconds delay = thinkingDelay(EngineLevel::HARD, 20, 0ms, random);
            EXPECT_GE(delay, 1000ms);
            EXPECT_LE(delay, 3000ms);
        }
    }

} // namespace test
