/**
 * @file      benchmark.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Performance benchmarks : move generation (perft) and search.
 */

#ifndef BENCHMARK_H_
#define BENCHMARK_H_

#include <cstdint>

#include "engine/game/game.h"
#include "engine/game/search_stack.h"

namespace engine::benchmark
{
    inline constexpr int MAX_PERFT_DEPTH = 10;     // Deepest perft benchmark
    inline constexpr int MAX_SEARCH_DEPTH = 20;    // Deepest search benchmark
    inline constexpr int DEFAULT_SEARCH_DEPTH = 7; // Search benchmark's depth when none is given

    /**
     * @brief Count the leaves of the tree of legal moves from a position (perft).
     *
     * @param [in, out] game  : the position, whose moves are generated
     * @param [in, out] stack : stack used to make / unmake the moves
     * @param [in]      depth : depth to explore
     * @return uint64_t : the number of leaves
     */
    uint64_t perft(game::Game& game, game::SearchStack& stack, int depth) noexcept;

    /**
     * @brief Perft, with each root move's branch explored in parallel (oneTBB).
     *
     * @param [in, out] game  : the root position
     * @param [in]      depth : depth to explore
     * @return uint64_t : the number of leaves
     */
    uint64_t parallelPerft(game::Game& game, int depth) noexcept;

    /**
     * @brief Measure move generation : a parallel perft on each benchmark position.
     * Prints each position's nodes, time and speed, then a summary.
     *
     * @param [in] depth : perft depth, in [1, MAX_PERFT_DEPTH]
     */
    void runPerftBenchmark(int depth);

    /**
     * @brief Measure the search : a single-threaded search at a fixed depth on each benchmark position,
     * with an empty transposition table. The total node count is deterministic : it changes only when the
     * search's behavior changes (its "signature"), whatever the machine.
     *
     * @param [in] depth : search depth, in [1, MAX_SEARCH_DEPTH]
     */
    void runSearchBenchmark(int depth);

} // namespace engine::benchmark

#endif // BENCHMARK_H_
