/**
 * @file      test_game_status.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the game history (playMove / undoMove) and the end of game detection.
 */

#include <format>
#include <vector>

#include "test_utils.h"

namespace test
{
    using namespace engine::core;
    using namespace engine::game;
    using namespace engine::board;

    /**
     * @brief Play a sequence of UCI moves, failing the test if one of them is rejected.
     *
     * @param [in, out] game  : the game to play the moves in
     * @param [in]      moves : the moves to play, in UCI notation
     */
    inline void playUciMoves(Game& game, const std::vector<std::string>& moves)
    {
        for (const std::string& uci : moves)
        {
            std::expected<void, std::string> played = game.playUciMove(uci);
            ASSERT_TRUE(played.has_value()) << uci << " : " << played.error();
        }
    }

    // ---------------------------------------------------------------------
    // 1. HISTORY
    // ---------------------------------------------------------------------

    // Scenario: played moves are recorded in order.
    TEST(GameHistoryTest, PlayMoveRecordsHistory)
    {
        Game game{};
        playUciMoves(game, {"e2e4", "e7e5", "g1f3"});

        ASSERT_EQ(game.getHistory().size(), 3);
        EXPECT_EQ(game.getHistory()[0].toUci(), "e2e4");
        EXPECT_EQ(game.getHistory()[1].toUci(), "e7e5");
        EXPECT_EQ(game.getHistory()[2].toUci(), "g1f3");
    }

    // Scenario: a move absent from the legal moves list is rejected.
    TEST(GameHistoryTest, PlayIllegalMoveIsRejected)
    {
        Game game{};
        Move illegal{12, 36, MoveType::QUIET, Piece::PAWN}; // e2 -> e5

        EXPECT_FALSE(game.playMove(illegal).has_value());
        EXPECT_TRUE(game.getHistory().empty());
        EXPECT_EQ(game.toFen(), START_FEN);
    }

    // Scenario: undoing restores the previous position, its legal moves and the history.
    TEST(GameHistoryTest, UndoMove)
    {
        Game game{};
        EXPECT_FALSE(game.undoMove());

        playUciMoves(game, {"e2e4", "d7d5"});
        const std::string fenAfterE4 = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";

        playUciMoves(game, {"e4d5"});
        ASSERT_TRUE(game.undoMove());
        ASSERT_TRUE(game.undoMove());

        EXPECT_EQ(game.toFen(), fenAfterE4);
        EXPECT_EQ(game.getHistory().size(), 1);
        EXPECT_EQ(game.m_moveList.size(), Game{fenAfterE4}.m_moveList.size());

        ASSERT_TRUE(game.undoMove());
        EXPECT_EQ(game.toFen(), START_FEN);
        EXPECT_FALSE(game.undoMove());
    }

    // Scenario: undoing a game started from a FEN goes back to that FEN.
    TEST(GameHistoryTest, UndoMoveFromFen)
    {
        Game game{FEN_2};
        playUciMoves(game, {"e1g1"});

        ASSERT_TRUE(game.undoMove());
        EXPECT_EQ(game.toFen(), FEN_2);
        EXPECT_EQ(game.getStartFen(), FEN_2);
    }

    // Scenario: a game longer than SearchStack::MAX_PLY plies can be played and undone.
    // Each segment shuffles the kings 3 times (no fivefold repetition) then pushes one pawn per side.
    TEST(GameHistoryTest, LongGameOverUnmakeStackSize)
    {
        Game game{"7k/4pppp/8/8/8/8/PPPP4/K7 w - - 0 1"};

        for (int segment = 0; segment < 20; segment++)
        {
            for (int cycle = 0; cycle < 3; cycle++)
            {
                playUciMoves(game, {"a1b1", "h8g8", "b1a1", "g8h8"});
            }

            // White pushes files a -> d from rank 2 to 7, Black files e -> h from rank 7 to 2
            const char whiteFile = static_cast<char>('a' + segment / 5);
            const char blackFile = static_cast<char>('e' + segment / 5);
            const int whiteRank = 2 + segment % 5;
            const int blackRank = 7 - segment % 5;

            playUciMoves(game, {std::format("{}{}{}{}", whiteFile, whiteRank, whiteFile, whiteRank + 1),
                                std::format("{}{}{}{}", blackFile, blackRank, blackFile, blackRank - 1)});

            ASSERT_EQ(game.getStatus(), GameStatus::ONGOING);
        }

        EXPECT_EQ(game.getHistory().size(), 280);
        EXPECT_EQ(game.toFen(), "7k/PPPP4/8/8/8/8/4pppp/K7 w - - 0 141");

        ASSERT_TRUE(game.undoMove());
        EXPECT_EQ(game.getHistory().size(), 279);
        EXPECT_EQ(game.toFen(), "7k/PPPP4/8/8/8/7p/4ppp1/K7 b - - 0 140");
    }

    // ---------------------------------------------------------------------
    // 2. END OF GAME
    // ---------------------------------------------------------------------

    // Scenario: the starting position is ongoing.
    TEST(GameStatusTest, Ongoing)
    {
        const Game game{};

        EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
        EXPECT_FALSE(game.isThreefoldRepetition());
        EXPECT_FALSE(game.isFiftyMovesRule());
        EXPECT_FALSE(game.isInsufficientMaterial());
    }

    // Scenario: fool's mate ends the game, no more moves can be played.
    TEST(GameStatusTest, Checkmate)
    {
        Game game{};
        playUciMoves(game, {"f2f3", "e7e5", "g2g4", "d8h4"});

        EXPECT_EQ(game.getStatus(), GameStatus::CHECKMATE);
        EXPECT_FALSE(game.playUciMove("a2a3").has_value());

        // Undoing the mating move resumes the game
        ASSERT_TRUE(game.undoMove());
        EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);
    }

    // Scenario: the side to move has no legal move but is not in check.
    TEST(GameStatusTest, Stalemate)
    {
        Game game{"7k/8/6K1/8/8/8/8/5Q2 w - - 0 1"};
        playUciMoves(game, {"f1f7"});

        EXPECT_EQ(game.getStatus(), GameStatus::STALEMATE);
        EXPECT_FALSE(game.playUciMove("h8g8").has_value());
    }

    // Scenario: material combinations that can't lead to a checkmate.
    TEST(GameStatusTest, InsufficientMaterial)
    {
        // Insufficient
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/8 w - - 0 1"}.getStatus(), GameStatus::INSUFFICIENT_MATERIAL);   // K vs K
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/6N1 w - - 0 1"}.getStatus(), GameStatus::INSUFFICIENT_MATERIAL); // KN vs K
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/5b2 w - - 0 1"}.getStatus(), GameStatus::INSUFFICIENT_MATERIAL); // K vs KB
        EXPECT_EQ(Game{"5b2/8/4k3/8/8/4K3/8/2B5 w - - 0 1"}.getStatus(),
                  GameStatus::INSUFFICIENT_MATERIAL); // KB vs KB, both on dark squares

        // Sufficient
        EXPECT_EQ(Game{"2b5/8/4k3/8/8/4K3/8/2B5 w - - 0 1"}.getStatus(), GameStatus::ONGOING); // opposite bishops
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/1N4N1 w - - 0 1"}.getStatus(), GameStatus::ONGOING); // KNN vs K
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/1n4B1 w - - 0 1"}.getStatus(), GameStatus::ONGOING); // KB vs KN
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/P7/8 w - - 0 1"}.getStatus(), GameStatus::ONGOING);    // pawn
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/R7 w - - 0 1"}.getStatus(), GameStatus::ONGOING);    // rook
        EXPECT_EQ(Game{"8/8/4k3/8/8/4K3/8/q7 w - - 0 1"}.getStatus(), GameStatus::ONGOING);    // queen

        // Capturing the last piece ends the game
        Game game{"8/8/4k3/8/8/4K3/3q4/8 w - - 0 1"};
        playUciMoves(game, {"e3d2"});
        EXPECT_EQ(game.getStatus(), GameStatus::INSUFFICIENT_MATERIAL);
    }

    // Scenario: threefold repetition can be claimed, fivefold repetition ends the game.
    TEST(GameStatusTest, Repetitions)
    {
        Game game{};
        const std::vector<std::string> cycle = {"g1f3", "g8f6", "f3g1", "f6g8"};

        playUciMoves(game, cycle);
        EXPECT_FALSE(game.isThreefoldRepetition());

        playUciMoves(game, cycle); // Starting position reached 3 times
        EXPECT_TRUE(game.isThreefoldRepetition());
        EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);

        playUciMoves(game, cycle);
        playUciMoves(game, {"g1f3", "g8f6", "f3g1"});
        EXPECT_EQ(game.getStatus(), GameStatus::ONGOING);

        playUciMoves(game, {"f6g8"}); // Starting position reached 5 times
        EXPECT_EQ(game.getStatus(), GameStatus::FIVEFOLD_REPETITION);
        EXPECT_FALSE(game.playUciMove("g1f3").has_value());
    }

    // Scenario: an en passant square only matters for repetitions if the capture is possible.
    TEST(GameStatusTest, RepetitionsWithEnPassantSquare)
    {
        const std::vector<std::string> cycle = {"e8d8", "e1d1", "d8e8", "d1e1"};

        // No black pawn can capture e3 : the starting position counts as a repetition
        Game noCapture{"4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1"};
        playUciMoves(noCapture, cycle);
        playUciMoves(noCapture, cycle);
        EXPECT_TRUE(noCapture.isThreefoldRepetition());

        // The d4 pawn can capture e3 : the starting position differs from the next ones
        Game capture{"4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1"};
        playUciMoves(capture, cycle);
        playUciMoves(capture, cycle);
        EXPECT_FALSE(capture.isThreefoldRepetition());

        playUciMoves(capture, cycle);
        EXPECT_TRUE(capture.isThreefoldRepetition());
    }

    // Scenario: the fifty moves rule can be claimed, the seventy-five moves rule ends the game.
    TEST(GameStatusTest, FiftyAndSeventyFiveMoves)
    {
        Game fifty{"4k3/8/8/8/8/8/8/R3K3 w - - 99 80"};
        EXPECT_FALSE(fifty.isFiftyMovesRule());

        playUciMoves(fifty, {"e1e2"});
        EXPECT_TRUE(fifty.isFiftyMovesRule());
        EXPECT_EQ(fifty.getStatus(), GameStatus::ONGOING);

        Game seventyFive{"4k3/8/8/8/8/8/8/R3K3 w - - 149 80"};
        EXPECT_EQ(seventyFive.getStatus(), GameStatus::ONGOING);

        playUciMoves(seventyFive, {"e1e2"});
        EXPECT_EQ(seventyFive.getStatus(), GameStatus::SEVENTY_FIVE_MOVES);
        EXPECT_FALSE(seventyFive.playUciMove("e8e7").has_value());
    }

    // Scenario: a checkmate on the 150th half move wins the game instead of drawing it.
    TEST(GameStatusTest, CheckmatePrevailsOverSeventyFiveMoves)
    {
        Game game{"6k1/5ppp/8/8/8/8/8/R5K1 w - - 149 80"};
        playUciMoves(game, {"a1a8"});

        EXPECT_EQ(game.getStatus(), GameStatus::CHECKMATE);
    }
} // namespace test
