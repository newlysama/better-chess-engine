/**
 * @file      search_benchmark.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Benchmark of the search, at a fixed depth.
 */

#include <format>
#include <string>
#include <vector>

#include "engine/benchmark/benchmark.h"
#include "engine/benchmark/positions.h"
#include "engine/benchmark/report.h"
#include "engine/search/search.h"

namespace engine::benchmark
{
    using Clock = std::chrono::steady_clock;

    void runSearchBenchmark(int depth)
    {
        printHeader("search", depth, 1);

        std::vector<Measure> measures;
        measures.reserve(POSITIONS.size());

        search::Searcher searcher;
        search::SearchLimits limits;
        limits.depth = depth;

        for (std::string_view fen : POSITIONS)
        {
            // Every position starts from an empty table : the node count only depends on the search
            searcher.clear();
            game::Game game{std::string(fen)};

            const auto start = Clock::now();
            const search::SearchResult result = searcher.search(game, limits);
            const auto time = std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start);
            const std::string bestMove = result.bestMove.has_value() ? result.bestMove->toUci() : "none";

            measures.push_back({fen, result.nodes, time, std::format("best {} | score {}", bestMove, result.score)});
            printMeasure(measures.size(), measures.back());
        }

        printSummary(measures);
    }

} // namespace engine::benchmark
