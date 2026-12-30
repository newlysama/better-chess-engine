/**
 * @file      test_see.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the static exchange evaluation : winning, losing and equal captures, x-rays, the king.
 */

#include <gtest/gtest.h>

#include "engine/game/game.h"
#include "engine/search/see.h"

namespace test
{
    using namespace engine;
    using search::SEE_VALUES;

    /**
     * @brief The SEE of a legal move, given in UCI notation, in a position.
     */
    int seeOf(const std::string& fen, std::string_view uci)
    {
        const game::Game game{fen};
        for (const game::Move& move : game.m_moveList)
        {
            if (move.toUci() == uci)
            {
                return search::see(game.m_state, move);
            }
        }
        ADD_FAILURE() << uci << " is not legal in " << fen;
        return 0;
    }

    // Scenario: taking an undefended piece wins it.
    TEST(SeeTest, UndefendedPiece)
    {
        EXPECT_EQ(seeOf("4k3/8/8/4p3/8/8/8/4R1K1 w - - 0 1", "e1e5"), SEE_VALUES[core::PAWN]);
    }

    // Scenario: taking a pawn defended by a pawn with the queen loses the queen for a pawn.
    TEST(SeeTest, DefendedPawnTakenByTheQueen)
    {
        EXPECT_EQ(seeOf("4k3/8/3p4/4p3/8/8/8/4Q1K1 w - - 0 1", "e1e5"),
                  SEE_VALUES[core::PAWN] - SEE_VALUES[core::QUEEN]);
    }

    // Scenario: knight for knight, the pawn recapturing : an equal trade.
    TEST(SeeTest, EqualTrade)
    {
        EXPECT_EQ(seeOf("4k3/8/3p4/4n3/8/3N4/8/4K3 w - - 0 1", "d3e5"), 0);
    }

    // Scenario: the second rook, behind the first one, recaptures through it (x-ray).
    TEST(SeeTest, XRay)
    {
        // Rxe5 rxe5 Rxe5 : a pawn won
        EXPECT_EQ(seeOf("4r1k1/8/8/4p3/8/8/4R3/4R1K1 w - - 0 1", "e2e5"), SEE_VALUES[core::PAWN]);
        // Without the second rook : the rook is lost for a pawn
        EXPECT_EQ(seeOf("4r1k1/8/8/4p3/8/8/4R3/6K1 w - - 0 1", "e2e5"),
                  SEE_VALUES[core::PAWN] - SEE_VALUES[core::ROOK]);
    }

    // Scenario: a side stops the exchange when going on would lose material.
    TEST(SeeTest, StopsWhenGoingOnLoses)
    {
        // Pxd5 : the queen won't recapture (the bishop would take it), so a knight is won
        EXPECT_EQ(seeOf("3qk3/8/8/3n4/4P3/5B2/8/4K3 w - - 0 1", "e4d5"), SEE_VALUES[core::KNIGHT]);
    }

    // Scenario: the king can't recapture a defended piece.
    TEST(SeeTest, KingCanOnlyRecaptureLast)
    {
        // Rxf7 : nothing defends the rook, so the king takes it back
        EXPECT_EQ(seeOf("6k1/5p2/8/8/8/8/8/5RK1 w - - 0 1", "f1f7"), SEE_VALUES[core::PAWN] - SEE_VALUES[core::ROOK]);
        // With the queen defending f7 (from b3), the king can't take the rook
        EXPECT_EQ(seeOf("6k1/5p2/8/8/8/1Q6/8/5RK1 w - - 0 1", "f1f7"), SEE_VALUES[core::PAWN]);
    }

    // Scenario: en passant captures a pawn ; quiet moves exchange nothing.
    TEST(SeeTest, EnPassantAndQuietMoves)
    {
        EXPECT_EQ(seeOf("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1", "e5d6"), SEE_VALUES[core::PAWN]);
        EXPECT_EQ(seeOf("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1", "e2e4"), 0);
    }

} // namespace test
