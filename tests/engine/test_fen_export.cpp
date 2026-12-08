/**
 * @file      test_fen_export.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the State/Game export to FEN notation.
 */

#include "test_utils.h"

namespace test
{
    using namespace engine::core;
    using namespace engine::game;
    using namespace engine::board;

    // Scenario: lowercase algebraic notation of squares, invalid squares give "-".
    TEST(FenExportTest, SquareToAlgebraic)
    {
        EXPECT_EQ(utils::squareToAlgebraic(0), "a1");
        EXPECT_EQ(utils::squareToAlgebraic(7), "h1");
        EXPECT_EQ(utils::squareToAlgebraic(28), "e4");
        EXPECT_EQ(utils::squareToAlgebraic(63), "h8");
        EXPECT_EQ(utils::squareToAlgebraic(-1), "-");
        EXPECT_EQ(utils::squareToAlgebraic(64), "-");
    }

    // Scenario: the default constructor exports the starting position.
    TEST(FenExportTest, DefaultConstructorExportsStartFen)
    {
        const Game game{};

        EXPECT_EQ(game.toFen(), START_FEN);
        EXPECT_EQ(game.getStartFen(), START_FEN);
    }

    // Scenario: parsing then exporting a FEN gives back the same string.
    TEST(FenExportTest, RoundTrip)
    {
        const std::array<std::string, 10> fens = {
            FEN_1,
            FEN_2,
            FEN_3,
            FEN_4,
            FEN_5,
            FEN_6,
            "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2", // en passant square
            "r3k2r/8/8/8/8/8/8/R3K2R b Kq - 5 30",                           // partial castling rights
            "8/8/8/8/8/8/8/k6K w - - 99 120",                                // only kings
            "1n2k1n1/P6P/8/8/8/8/p6p/1N2K1N1 b - - 0 1",                     // promotions ahead
        };

        for (const std::string& fen : fens)
        {
            const Game game{fen};
            EXPECT_EQ(game.toFen(), fen);
        }
    }

    // Scenario: the exported FEN follows the moves played (en passant square, clocks, castling rights).
    TEST(FenExportTest, FollowsPlayedMoves)
    {
        Game game{};

        ASSERT_TRUE(game.playUciMove("e2e4"));
        EXPECT_EQ(game.toFen(), "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");

        ASSERT_TRUE(game.playUciMove("g8f6"));
        EXPECT_EQ(game.toFen(), "rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 1 2");

        ASSERT_TRUE(game.playUciMove("e1e2"));
        EXPECT_EQ(game.toFen(), "rnbqkb1r/pppppppp/5n2/8/4P3/8/PPPPKPPP/RNBQ1BNR b kq - 2 2");

        ASSERT_TRUE(game.playUciMove("f6e4"));
        EXPECT_EQ(game.toFen(), "rnbqkb1r/pppppppp/8/8/4n3/8/PPPPKPPP/RNBQ1BNR w kq - 0 3");
    }

    // Scenario: castling moves both the king and the rook, and removes the castling rights.
    TEST(FenExportTest, FollowsCastling)
    {
        Game game{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

        ASSERT_TRUE(game.playUciMove("e1g1"));
        EXPECT_EQ(game.toFen(), "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1");

        ASSERT_TRUE(game.playUciMove("e8c8"));
        EXPECT_EQ(game.toFen(), "2kr3r/8/8/8/8/8/8/R4RK1 w - - 2 2");
    }
} // namespace test
