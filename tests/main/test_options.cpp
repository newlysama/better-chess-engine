/**
 * @file      test_options.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the command-line options : a game in the console (FEN, color, engine level, two-player mode)
 * and the benchmarks.
 */

#include <gtest/gtest.h>

#include "main/options.h"

namespace test
{
    using namespace options;
    using engine::core::Color;
    using engine::search::EngineLevel;

    const std::string USAGE = "usage";

    /**
     * @brief Parse game options from a list of arguments.
     */
    std::expected<Options, std::string> parseGame(const std::vector<std::string>& args)
    {
        Options opt;
        auto parsed = parseGameOptions(args, opt, USAGE);
        if (!parsed)
        {
            return std::unexpected(parsed.error());
        }
        return opt;
    }

    // Scenario: without options, the color and level are asked : none is set.
    TEST(OptionsTest, NoOptionAsksEverything)
    {
        auto opt = parseGame({});
        ASSERT_TRUE(opt.has_value());
        EXPECT_FALSE(opt->color.has_value());
        EXPECT_FALSE(opt->level.has_value());
        EXPECT_FALSE(opt->fen.has_value());
        EXPECT_FALSE(opt->pvp);
    }

    // Scenario: color and level, in any order.
    TEST(OptionsTest, ColorAndLevelInAnyOrder)
    {
        auto opt = parseGame({"--white", "--easy"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->color, Color::WHITE);
        EXPECT_EQ(opt->level, EngineLevel::EASY);

        opt = parseGame({"--hard", "--black"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->color, Color::BLACK);
        EXPECT_EQ(opt->level, EngineLevel::HARD);

        opt = parseGame({"--max"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->level, EngineLevel::MAX);
    }

    // Scenario: only one of them is given, the other is asked.
    TEST(OptionsTest, OneOfThem)
    {
        auto opt = parseGame({"--medium"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_FALSE(opt->color.has_value());
        EXPECT_EQ(opt->level, EngineLevel::MEDIUM);

        opt = parseGame({"--black"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->color, Color::BLACK);
        EXPECT_FALSE(opt->level.has_value());
    }

    // Scenario: --random picks a color.
    TEST(OptionsTest, RandomColor)
    {
        auto opt = parseGame({"--random", "--medium"});
        ASSERT_TRUE(opt.has_value());
        ASSERT_TRUE(opt->color.has_value());
        EXPECT_TRUE(opt->color == Color::WHITE || opt->color == Color::BLACK);
    }

    // Scenario: the FEN goes with the other options, before or after them.
    TEST(OptionsTest, FenWithTheOtherOptions)
    {
        const std::string fen = "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1";

        auto opt = parseGame({"--fen", fen, "--white", "--hard"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->fen, fen);
        EXPECT_EQ(opt->color, Color::WHITE);

        opt = parseGame({"--easy", "--fen", fen});
        ASSERT_TRUE(opt.has_value());
        EXPECT_EQ(opt->fen, fen);
        EXPECT_EQ(opt->level, EngineLevel::EASY);
    }

    // Scenario: --pvp is a game between two players, optionally from a FEN.
    TEST(OptionsTest, TwoPlayers)
    {
        auto opt = parseGame({"--pvp"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_TRUE(opt->pvp);

        opt = parseGame({"--fen", "8/8/8/8/8/8/8/K6k w - - 0 1", "--pvp"});
        ASSERT_TRUE(opt.has_value());
        EXPECT_TRUE(opt->pvp);
        EXPECT_TRUE(opt->fen.has_value());
    }

    // Scenario: repeated or conflicting options are refused, with a clear message.
    TEST(OptionsTest, ConflictsAreRefused)
    {
        EXPECT_EQ(parseGame({"--white", "--black"}).error(), "Choose one color : --white, --black or --random");
        EXPECT_EQ(parseGame({"--white", "--white"}).error(), "Choose one color : --white, --black or --random");
        EXPECT_EQ(parseGame({"--easy", "--hard"}).error(), "Choose one level : --easy, --medium, --hard or --max");
        EXPECT_EQ(parseGame({"--fen", "a", "--fen", "b"}).error(), "Give one FEN only");
        EXPECT_FALSE(parseGame({"--pvp", "--white"}).has_value());
        EXPECT_FALSE(parseGame({"--hard", "--pvp"}).has_value());
    }

    // Scenario: unknown options and a FEN without value show the usage.
    TEST(OptionsTest, UnknownOptions)
    {
        EXPECT_EQ(parseGame({"--fen"}).error(), USAGE);
        EXPECT_EQ(parseGame({"--grandmaster"}).error(), USAGE);
        EXPECT_EQ(parseGame({"white"}).error(), USAGE);
        EXPECT_EQ(parseGame({"--"}).error(), USAGE);
    }

    // Scenario: the perft benchmark needs a depth, the search benchmark has a default one.
    TEST(OptionsTest, Benchmarks)
    {
        Options opt;
        ASSERT_TRUE(parseBenchOptions({"--bench", "perft", "6"}, opt).has_value());
        EXPECT_EQ(opt.benchmark, Benchmark::PERFT);
        EXPECT_EQ(opt.benchmark_depth, 6);

        opt = Options{};
        ASSERT_TRUE(parseBenchOptions({"--bench", "search"}, opt).has_value());
        EXPECT_EQ(opt.benchmark, Benchmark::SEARCH);
        EXPECT_EQ(opt.benchmark_depth, engine::benchmark::DEFAULT_SEARCH_DEPTH);

        opt = Options{};
        ASSERT_TRUE(parseBenchOptions({"--bench", "search", "12"}, opt).has_value());
        EXPECT_EQ(opt.benchmark_depth, 12);
    }

    // Scenario: invalid benchmarks and depths show the usage.
    TEST(OptionsTest, InvalidBenchmarks)
    {
        for (const std::vector<std::string>& args : std::vector<std::vector<std::string>>{
                 {"--bench"},
                 {"--bench", "perft"},
                 {"--bench", "6"},
                 {"--bench", "perft", "0"},
                 {"--bench", "perft", "11"},
                 {"--bench", "search", "21"},
                 {"--bench", "search", "7x"},
                 {"--bench", "search", "7", "8"},
                 {"--bench", "nodes", "7"},
        })
        {
            Options opt;
            auto parsed = parseBenchOptions(args, opt);
            ASSERT_FALSE(parsed.has_value());
            EXPECT_EQ(parsed.error(), BENCH_USAGE);
            EXPECT_FALSE(opt.benchmark.has_value());
        }
    }

} // namespace test
