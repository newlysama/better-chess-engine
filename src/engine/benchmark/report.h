/**
 * @file      report.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Printing of the benchmarks' results.
 */

#ifndef BENCHMARK_REPORT_H_
#define BENCHMARK_REPORT_H_

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace engine::benchmark
{
    /**
     * @struct Measure
     * @brief The result of a benchmark on one position.
     */
    struct Measure
    {
        std::string_view fen;           // The position
        uint64_t nodes = 0;             // Nodes counted or searched
        std::chrono::microseconds time; // Time spent
        std::string details;            // Extra information (e.g. the search's best move and score)
    };

    /**
     * @brief Print the header of a benchmark : engine version, build, benchmark kind, depth and threads.
     *
     * @param [in] kind    : "perft" or "search"
     * @param [in] depth   : the benchmark's depth
     * @param [in] threads : the number of threads used
     */
    void printHeader(std::string_view kind, int depth, unsigned threads);

    /**
     * @brief Print the result of one position.
     *
     * @param [in] index   : the position's number, from 1
     * @param [in] measure : its result
     */
    void printMeasure(std::size_t index, const Measure& measure);

    /**
     * @brief Print the summary of a benchmark : total nodes and time, overall, minimum and maximum speeds.
     *
     * @param [in] measures : the result of each position
     */
    void printSummary(const std::vector<Measure>& measures);

} // namespace engine::benchmark

#endif // BENCHMARK_REPORT_H_
