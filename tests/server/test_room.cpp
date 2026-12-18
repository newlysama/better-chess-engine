/**
 * @file      test_room.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the Room class : seats, turns, draw offers and results.
 */

#include <gtest/gtest.h>

#include "server/core/room.h"

namespace test
{
    using namespace server::core;
    using engine::core::Color;

    /**
     * @brief Build a room where "white" and "black" are seated : the game is running.
     */
    inline Room makePlayingRoom()
    {
        Room room{"ABCDEF"};
        EXPECT_TRUE(room.takeSeat("white", Color::WHITE).has_value());
        EXPECT_TRUE(room.takeSeat("black", Color::BLACK).has_value());
        return room;
    }

    // ---------------------------------------------------------------------
    // 1. SEATS
    // ---------------------------------------------------------------------

    // Scenario: the game starts once both seats are taken.
    TEST(RoomTest, GameStartsWhenBothSeatsAreTaken)
    {
        Room room{"ABCDEF"};
        EXPECT_EQ(room.getPhase(), RoomPhase::WAITING);
        EXPECT_EQ(room.getFreeSeat(), Color::WHITE);

        ASSERT_TRUE(room.takeSeat("alice", Color::BLACK).has_value());
        EXPECT_EQ(room.getPhase(), RoomPhase::WAITING);
        EXPECT_EQ(room.getFreeSeat(), Color::WHITE);
        EXPECT_EQ(room.getColorOf("alice"), Color::BLACK);

        ASSERT_TRUE(room.takeSeat("bob", Color::WHITE).has_value());
        EXPECT_EQ(room.getPhase(), RoomPhase::PLAYING);
        EXPECT_FALSE(room.getFreeSeat().has_value());
    }

    // Scenario: a taken seat, a second seat for the same player, or a seat in a running game are refused.
    TEST(RoomTest, InvalidSeats)
    {
        Room room{"ABCDEF"};
        ASSERT_TRUE(room.takeSeat("alice", Color::WHITE).has_value());

        EXPECT_FALSE(room.takeSeat("bob", Color::WHITE).has_value());
        EXPECT_FALSE(room.takeSeat("alice", Color::BLACK).has_value());

        ASSERT_TRUE(room.takeSeat("bob", Color::BLACK).has_value());
        EXPECT_FALSE(room.releaseSeat("bob").has_value());
    }

    // Scenario: a seat can be released before the game starts.
    TEST(RoomTest, ReleaseSeat)
    {
        Room room{"ABCDEF"};
        ASSERT_TRUE(room.takeSeat("alice", Color::WHITE).has_value());

        EXPECT_FALSE(room.releaseSeat("bob").has_value());
        ASSERT_TRUE(room.releaseSeat("alice").has_value());
        EXPECT_FALSE(room.getSeat(Color::WHITE).has_value());
    }

    // Scenario: spectators can't be seated players of the room.
    TEST(RoomTest, Spectators)
    {
        Room room = makePlayingRoom();

        EXPECT_FALSE(room.addSpectator("white").has_value());
        ASSERT_TRUE(room.addSpectator("carol").has_value());
        EXPECT_TRUE(room.getSpectators().contains("carol"));

        // Spectators can't play
        EXPECT_FALSE(room.playMove("carol", "e2e4").has_value());

        EXPECT_TRUE(room.removeSpectator("carol"));
        EXPECT_FALSE(room.removeSpectator("carol"));
    }

    // Scenario: the engine takes a seat, and plays with its token.
    TEST(RoomTest, RoomWithTheEngine)
    {
        Room room{"ABCDEF"};
        ASSERT_TRUE(room.takeSeat("alice", Color::BLACK).has_value());
        ASSERT_TRUE(room.seatEngine(Color::WHITE, EngineLevel::HARD).has_value());

        EXPECT_EQ(room.getPhase(), RoomPhase::PLAYING);
        EXPECT_EQ(room.getEngineColor(), Color::WHITE);
        EXPECT_EQ(room.getEngineLevel(), EngineLevel::HARD);
        EXPECT_TRUE(room.isEngineToMove());

        ASSERT_TRUE(room.playMove(ENGINE_TOKEN, "e2e4").has_value());
        EXPECT_FALSE(room.isEngineToMove());

        // A human game has no engine
        Room human{"GHJKMN"};
        EXPECT_FALSE(human.getEngineColor().has_value());
        EXPECT_FALSE(human.isEngineToMove());
    }

    // ---------------------------------------------------------------------
    // 2. MOVES
    // ---------------------------------------------------------------------

    // Scenario: players can only move on their turn, and only legal moves.
    TEST(RoomTest, Turns)
    {
        Room room = makePlayingRoom();

        EXPECT_FALSE(room.playMove("black", "e7e5").has_value());
        EXPECT_FALSE(room.playMove("white", "e2e5").has_value());
        ASSERT_TRUE(room.playMove("white", "e2e4").has_value());
        EXPECT_FALSE(room.playMove("white", "d2d4").has_value());
        ASSERT_TRUE(room.playMove("black", "e7e5").has_value());

        EXPECT_EQ(room.getGame().getHistory().size(), 2);
    }

    // Scenario: no move before the game starts.
    TEST(RoomTest, NoMoveBeforeStart)
    {
        Room room{"ABCDEF"};
        ASSERT_TRUE(room.takeSeat("white", Color::WHITE).has_value());

        EXPECT_FALSE(room.playMove("white", "e2e4").has_value());
    }

    // ---------------------------------------------------------------------
    // 3. RESULTS
    // ---------------------------------------------------------------------

    // Scenario: checkmate ends the game, the mating player wins.
    TEST(RoomTest, Checkmate)
    {
        Room room = makePlayingRoom();

        for (auto [token, uci] : {
                 std::pair{"white", "f2f3"},
                 {"black", "e7e5"},
                 {"white", "g2g4"},
                 {"black", "d8h4"}
        })
        {
            ASSERT_TRUE(room.playMove(token, uci).has_value()) << uci;
        }

        EXPECT_EQ(room.getPhase(), RoomPhase::FINISHED);
        EXPECT_EQ(room.getWinner(), Color::BLACK);
        EXPECT_EQ(room.getEndReason(), EndReason::CHECKMATE);
        EXPECT_FALSE(room.playMove("white", "a2a3").has_value());
    }

    // Scenario: resigning gives the win to the opponent.
    TEST(RoomTest, Resign)
    {
        Room room = makePlayingRoom();
        ASSERT_TRUE(room.resign("white").has_value());

        EXPECT_EQ(room.getPhase(), RoomPhase::FINISHED);
        EXPECT_EQ(room.getWinner(), Color::BLACK);
        EXPECT_EQ(room.getEndReason(), EndReason::RESIGNATION);
        EXPECT_FALSE(room.resign("black").has_value());
    }

    // Scenario: a draw offer can be accepted by the opponent only.
    TEST(RoomTest, DrawOfferAccepted)
    {
        Room room = makePlayingRoom();

        EXPECT_FALSE(room.acceptDraw("black").has_value());
        ASSERT_TRUE(room.offerDraw("white").has_value());
        EXPECT_EQ(room.getDrawOffer(), Color::WHITE);
        EXPECT_FALSE(room.offerDraw("white").has_value());
        EXPECT_FALSE(room.acceptDraw("white").has_value());

        ASSERT_TRUE(room.acceptDraw("black").has_value());
        EXPECT_EQ(room.getPhase(), RoomPhase::FINISHED);
        EXPECT_FALSE(room.getWinner().has_value());
        EXPECT_EQ(room.getEndReason(), EndReason::AGREEMENT);
    }

    // Scenario: offering a draw while the opponent's offer is pending accepts it.
    TEST(RoomTest, CrossedDrawOffers)
    {
        Room room = makePlayingRoom();
        ASSERT_TRUE(room.offerDraw("black").has_value());
        ASSERT_TRUE(room.offerDraw("white").has_value());

        EXPECT_EQ(room.getEndReason(), EndReason::AGREEMENT);
    }

    // Scenario: a draw offer is cancelled when declined, or when a move is played.
    TEST(RoomTest, DrawOfferDeclinedOrCancelled)
    {
        Room room = makePlayingRoom();

        ASSERT_TRUE(room.offerDraw("white").has_value());
        ASSERT_TRUE(room.declineDraw("black").has_value());
        EXPECT_FALSE(room.getDrawOffer().has_value());

        ASSERT_TRUE(room.offerDraw("black").has_value());
        ASSERT_TRUE(room.playMove("white", "e2e4").has_value());
        EXPECT_FALSE(room.getDrawOffer().has_value());
        EXPECT_EQ(room.getPhase(), RoomPhase::PLAYING);
    }

    // Scenario: a draw can be claimed on threefold repetition only.
    TEST(RoomTest, ClaimDraw)
    {
        Room room = makePlayingRoom();
        EXPECT_FALSE(room.canClaimDraw());
        EXPECT_FALSE(room.claimDraw("white").has_value());

        for (int i = 0; i < 2; i++)
        {
            ASSERT_TRUE(room.playMove("white", "g1f3").has_value());
            ASSERT_TRUE(room.playMove("black", "g8f6").has_value());
            ASSERT_TRUE(room.playMove("white", "f3g1").has_value());
            ASSERT_TRUE(room.playMove("black", "f6g8").has_value());
        }

        EXPECT_TRUE(room.canClaimDraw());
        ASSERT_TRUE(room.claimDraw("black").has_value());
        EXPECT_EQ(room.getEndReason(), EndReason::THREEFOLD_REPETITION);
        EXPECT_FALSE(room.getWinner().has_value());
    }

} // namespace test
