/**
 * @file      test_benchmark.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the benchmarks : perft counts, and the search's node count being deterministic.
 */

#include <gtest/gtest.h>

#include "engine/benchmark/benchmark.h"
#include "engine/benchmark/positions.h"
#include "engine/search/search.h"

namespace test
{
    using namespace engine;

    const std::string KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 10";

    // Scenario: the benchmark's perft counts the known number of positions.
    TEST(BenchmarkTest, PerftCountsAreExact)
    {
        game::Game start;
        game::SearchStack stack;
        EXPECT_EQ(benchmark::perft(start, stack, 4), 197'281ULL);

        game::Game kiwipete{KIWIPETE};
        EXPECT_EQ(benchmark::perft(kiwipete, stack, 3), 97'862ULL);
    }

    // Scenario: the parallel perft counts the same positions as the sequential one.
    TEST(BenchmarkTest, ParallelPerftMatchesPerft)
    {
        game::Game game{KIWIPETE};
        EXPECT_EQ(benchmark::parallelPerft(game, 3), 97'862ULL);

        game::Game start;
        EXPECT_EQ(benchmark::parallelPerft(start, 1), 20ULL);
        EXPECT_EQ(benchmark::parallelPerft(start, 0), 1ULL);
    }

    // Scenario: with an empty table, a fixed-depth search always searches the same nodes : the search
    // benchmark's total is a signature of the search's behavior.
    TEST(BenchmarkTest, SearchNodeCountIsDeterministic)
    {
        search::Searcher searcher(1);
        search::SearchLimits limits;
        limits.depth = 5;

        for (std::size_t i = 0; i < 3; i++)
        {
            const game::Game game{std::string(benchmark::POSITIONS[i])};

            searcher.clear();
            const uint64_t first = searcher.search(game, limits).nodes;
            searcher.clear();
            const uint64_t second = searcher.search(game, limits).nodes;

            EXPECT_GT(first, 0ULL);
            EXPECT_EQ(first, second) << benchmark::POSITIONS[i];
        }
    }

    // Scenario: every benchmark position is a valid FEN.
    TEST(BenchmarkTest, PositionsAreValid)
    {
        for (std::string_view fen : benchmark::POSITIONS)
        {
            EXPECT_NO_THROW(game::Game{std::string(fen)}) << fen;
        }
    }

} // namespace test
