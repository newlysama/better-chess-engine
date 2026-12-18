/**
 * @file      perft_benchmark.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Benchmark of move generation (perft).
 */

#include <functional>
#include <oneapi/tbb.h>
#include <string>
#include <vector>

#include "engine/benchmark/benchmark.h"
#include "engine/benchmark/positions.h"
#include "engine/benchmark/report.h"

namespace engine::benchmark
{
    using Clock = std::chrono::steady_clock;

    uint64_t perft(game::Game& game, game::SearchStack& stack, int depth) noexcept
    {
        if (depth == 0)
            return 1ULL;

        game.m_moveList.generateAllMoves(game.m_state);

        if (depth == 1)
            return game.m_moveList.size();

        uint64_t nodes = 0;
        for (const game::Move move : game.m_moveList)
        {
            stack.makeMove(game, move);
            nodes += perft(game, stack, depth - 1);
            stack.unmakeMove(game, move);
        }

        return nodes;
    }

    uint64_t parallelPerft(game::Game& game, int depth) noexcept
    {
        if (depth == 0)
            return 1ULL;

        game.m_moveList.generateAllMoves(game.m_state);

        if (depth == 1)
            return game.m_moveList.size();

        // Each thread explores some root moves, on its own copy of the game
        return tbb::parallel_reduce(
            tbb::blocked_range<std::size_t>(0, game.m_moveList.size()), uint64_t{0},
            [&](const tbb::blocked_range<std::size_t>& range, uint64_t local) -> uint64_t {
                game::Game localGame = game;
                game::SearchStack localStack;

                for (std::size_t i = range.begin(); i != range.end(); ++i)
                {
                    localStack.makeMove(localGame, game.m_moveList[i]);
                    local += perft(localGame, localStack, depth - 1);
                    localStack.unmakeMove(localGame, game.m_moveList[i]);
                }

                return local;
            },
            std::plus<uint64_t>());
    }

    void runPerftBenchmark(int depth)
    {
        printHeader("perft", depth, static_cast<unsigned>(tbb::info::default_concurrency()));

        std::vector<Measure> measures;
        measures.reserve(POSITIONS.size());

        for (std::string_view fen : POSITIONS)
        {
            game::Game game{std::string(fen)};

            const auto start = Clock::now();
            const uint64_t nodes = parallelPerft(game, depth);
            const auto time = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start);

            measures.push_back({fen, nodes, time, ""});
            printMeasure(measures.size(), measures.back());
        }

        printSummary(measures);
    }

} // namespace engine::benchmark
