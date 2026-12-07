/**
 * @file      const.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Provides constant values.
 */

#ifndef CONST_H_
#define CONST_H_

#include <string_view>
#include <unordered_map>

namespace engine::core
{
    /**
     * @brief FEN notation of the standard starting position
     */
    inline constexpr std::string_view START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

    // clang-format off
    /**
     * @brief Mapping string squares to square index values
     */
    inline const std::unordered_map<std::string_view, int> SQUARE_INDEX = {
        {"A1",  0}, {"a1",  0}, {"A2",  8}, {"a2",  8},
        {"A3", 16}, {"a3", 16}, {"A4", 24}, {"a4", 24},
        {"A5", 32}, {"a5", 32}, {"A6", 40}, {"a6", 40},
        {"A7", 48}, {"a7", 48}, {"A8", 56}, {"a8", 56},

        {"B1",  1}, {"b1",  1}, {"B2",  9}, {"b2",  9},
        {"B3", 17}, {"b3", 17}, {"B4", 25}, {"b4", 25},
        {"B5", 33}, {"b5", 33}, {"B6", 41}, {"b6", 41},
        {"B7", 49}, {"b7", 49}, {"B8", 57}, {"b8", 57},

        {"C1",  2}, {"c1",  2}, {"C2", 10}, {"c2", 10},
        {"C3", 18}, {"c3", 18}, {"C4", 26}, {"c4", 26},
        {"C5", 34}, {"c5", 34}, {"C6", 42}, {"c6", 42},
        {"C7", 50}, {"c7", 50}, {"C8", 58}, {"c8", 58},

        {"D1",  3}, {"d1",  3}, {"D2", 11}, {"d2", 11},
        {"D3", 19}, {"d3", 19}, {"D4", 27}, {"d4", 27},
        {"D5", 35}, {"d5", 35}, {"D6", 43}, {"d6", 43},
        {"D7", 51}, {"d7", 51}, {"D8", 59}, {"d8", 59},

        {"E1",  4}, {"e1",  4}, {"E2", 12}, {"e2", 12},
        {"E3", 20}, {"e3", 20}, {"E4", 28}, {"e4", 28},
        {"E5", 36}, {"e5", 36}, {"E6", 44}, {"e6", 44},
        {"E7", 52}, {"e7", 52}, {"E8", 60}, {"e8", 60},

        {"F1",  5}, {"f1",  5}, {"F2", 13}, {"f2", 13},
        {"F3", 21}, {"f3", 21}, {"F4", 29}, {"f4", 29},
        {"F5", 37}, {"f5", 37}, {"F6", 45}, {"f6", 45},
        {"F7", 53}, {"f7", 53}, {"F8", 61}, {"f8", 61},

        {"G1",  6}, {"g1",  6}, {"G2", 14}, {"g2", 14},
        {"G3", 22}, {"g3", 22}, {"G4", 30}, {"g4", 30},
        {"G5", 38}, {"g5", 38}, {"G6", 46}, {"g6", 46},
        {"G7", 54}, {"g7", 54}, {"G8", 62}, {"g8", 62},

        {"H1",  7}, {"h1",  7}, {"H2", 15}, {"h2", 15},
        {"H3", 23}, {"h3", 23}, {"H4", 31}, {"h4", 31},
        {"H5", 39}, {"h5", 39}, {"H6", 47}, {"h6", 47},
        {"H7", 55}, {"h7", 55}, {"H8", 63}, {"h8", 63},
    };
    // clang-format on
} // namespace engine::core

#endif // CONST_H