/**
 * @file      report.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Printing of the benchmarks' results : implementation.
 */

#include "engine/benchmark/report.h"

#include <algorithm>
#include <locale>
#include <optional>
#include <print>
#include <stdexcept>

#include "engine/benchmark/positions.h"

#ifndef PROJECT_VERSION
#define PROJECT_VERSION "unknown"
#endif

namespace engine::benchmark
{
    namespace
    {
        /**
         * @brief The build mode the binary was compiled with.
         */
        constexpr std::string_view buildMode() noexcept
        {
#if defined(BUILD_RELEASE)
            return "release";
#elif defined(BUILD_PROFILE)
            return "profile";
#elif defined(BUILD_DEBUG)
            return "debug";
#else
            return "test";
#endif
        }

        /**
         * @brief Nodes per second of a measure.
         */
        uint64_t nodesPerSecond(uint64_t nodes, std::chrono::microseconds time) noexcept
        {
            return time.count() > 0 ? static_cast<uint64_t>(static_cast<double>(nodes) * 1'000'000.0 /
                                                            static_cast<double>(time.count()))
                                    : 0;
        }

        /**
         * @brief Group thousands with commas when the locale is available ("1,234,567").
         */
        void useGroupingLocale() noexcept
        {
            try
            {
                std::locale::global(std::locale{"en_US.UTF-8"});
            }
            catch (const std::runtime_error&)
            {
                // Not installed : plain numbers
            }
        }
    } // namespace

    void printHeader(std::string_view kind, int depth, unsigned threads)
    {
        useGroupingLocale();

        std::println("Better Chess Engine {} : {} benchmark", PROJECT_VERSION, kind);
        std::println("Build     : {}", buildMode());
        std::println("Depth     : {}", depth);
        std::println("Threads   : {}", threads);
        std::println("Positions : {}", POSITIONS.size());
        std::println();
    }

    void printMeasure(std::size_t index, const Measure& measure)
    {
        std::println("[{:2}] {}", index, measure.fen);
        std::println("     nodes {:L} | time {:L} ms | nodes/s {:L}{}", measure.nodes, measure.time.count() / 1000,
                     nodesPerSecond(measure.nodes, measure.time),
                     measure.details.empty() ? "" : " | " + measure.details);
    }

    void printSummary(const std::vector<Measure>& measures)
    {
        uint64_t totalNodes = 0;
        std::chrono::microseconds totalTime{0};
        std::optional<uint64_t> minSpeed;
        uint64_t maxSpeed = 0;

        for (const Measure& measure : measures)
        {
            totalNodes += measure.nodes;
            totalTime += measure.time;

            // Positions done in less than a millisecond say nothing about the speed
            if (measure.time < std::chrono::milliseconds{1})
            {
                continue;
            }

            const uint64_t speed = nodesPerSecond(measure.nodes, measure.time);
            minSpeed = std::min(minSpeed.value_or(speed), speed);
            maxSpeed = std::max(maxSpeed, speed);
        }

        std::println();
        std::println("Total nodes     : {:L}", totalNodes);
        std::println("Total time      : {:L} ms", totalTime.count() / 1000);
        std::println("Nodes/second    : {:L}", nodesPerSecond(totalNodes, totalTime));
        std::println("Slowest position: {:L} nodes/s", minSpeed.value_or(0));
        std::println("Fastest position: {:L} nodes/s", maxSpeed);
    }

} // namespace engine::benchmark
