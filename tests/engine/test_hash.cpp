/**
 * @file      test_hash.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the incremental Zobrist hash : kept up to date by makeMove() / unmakeMove(),
 * it must always equal the hash computed from scratch.
 */

#include "test_utils.h"

namespace test
{
    using namespace engine::core;
    using namespace engine::game;
    using namespace engine::board;

    /**
     * @brief Explore every position up to a depth, checking at each node that the incremental hash
     * equals the hash computed from scratch, and that unmaking a move restores it.
     *
     * @param [in, out] game  : the game to explore
     * @param [in, out] stack : the search stack
     * @param [in]      depth : remaining depth
     *
     * @return uint64_t : the number of checked positions
     */
    uint64_t checkHashes(Game& game, SearchStack& stack, int depth)
    {
        EXPECT_EQ(game.getHash(), game.computeHash()) << game.toFen();
        if (depth == 0)
        {
            return 1;
        }

        uint64_t checked = 1;
        const uint64_t hash = game.getHash();
        const MoveList moves = game.m_moveList;

        for (const Move& move : moves)
        {
            stack.makeMove(game, move);
            game.m_moveList.generateAllMoves(game.m_state);

            checked += checkHashes(game, stack, depth - 1);

            stack.unmakeMove(game, move);
            EXPECT_EQ(game.getHash(), hash) << game.toFen() << " after unmaking " << move.toUci();
        }

        return checked;
    }

    /**
     * @brief Get the hash of a position, computed by a new game.
     */
    uint64_t hashOf(const std::string& fen)
    {
        return Game(fen).getHash();
    }

    // ---------------------------------------------------------------------
    // 1. INCREMENTAL HASH == HASH FROM SCRATCH, AT EVERY NODE
    // ---------------------------------------------------------------------

    TEST(HashTest, StartingPositionDepth4)
    {
        Game game(FEN_1);
        SearchStack stack;
        EXPECT_EQ(checkHashes(game, stack, 4), 206'604);
    }

    TEST(HashTest, KiwipeteDepth3)
    {
        // Castlings, en passant, promotions, pins
        Game game(FEN_2);
        SearchStack stack;
        EXPECT_GT(checkHashes(game, stack, 3), 0);
    }

    TEST(HashTest, EnPassantEndgameDepth5)
    {
        // Many en passant captures, legal or not (pins on the king's rank)
        Game game(FEN_3);
        SearchStack stack;
        EXPECT_GT(checkHashes(game, stack, 5), 0);
    }

    TEST(HashTest, PromotionsAndCastlingsDepth3)
    {
        Game game4(FEN_4);
        Game game5(FEN_5);
        Game game6(FEN_6);
        SearchStack stack;
        EXPECT_GT(checkHashes(game4, stack, 3), 0);
        EXPECT_GT(checkHashes(game5, stack, 3), 0);
        EXPECT_GT(checkHashes(game6, stack, 3), 0);
    }

    // ---------------------------------------------------------------------
    // 2. SAME POSITION, SAME HASH
    // ---------------------------------------------------------------------

    TEST(HashTest, PlayedMovesMatchTheResultingPosition)
    {
        Game game(FEN_1);
        for (std::string_view uci : {"e2e4", "c7c5", "g1f3", "d7d6"})
        {
            ASSERT_TRUE(game.playUciMove(uci).has_value());
        }

        EXPECT_EQ(game.getHash(), hashOf(game.toFen()));
        EXPECT_EQ(game.getHash(), hashOf("rnbqkbnr/pp2pppp/3p4/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3"));
    }

    TEST(HashTest, TranspositionsHaveTheSameHash)
    {
        Game a(FEN_1);
        Game b(FEN_1);
        for (std::string_view uci : {"g1f3", "g8f6", "b1c3", "b8c6"})
        {
            ASSERT_TRUE(a.playUciMove(uci).has_value());
        }
        for (std::string_view uci : {"b1c3", "b8c6", "g1f3", "g8f6"})
        {
            ASSERT_TRUE(b.playUciMove(uci).has_value());
        }

        EXPECT_EQ(a.getHash(), b.getHash());
    }

    TEST(HashTest, MoveCountersAreNotHashed)
    {
        // Back to the starting position, with other move counters
        Game game(FEN_1);
        for (std::string_view uci : {"g1f3", "g8f6", "f3g1", "f6g8"})
        {
            ASSERT_TRUE(game.playUciMove(uci).has_value());
        }

        EXPECT_EQ(game.getHash(), hashOf(FEN_1));
    }

    // ---------------------------------------------------------------------
    // 3. WHAT IS HASHED
    // ---------------------------------------------------------------------

    TEST(HashTest, SideToMoveIsHashed)
    {
        EXPECT_NE(hashOf("4k3/8/8/8/8/8/8/4K3 w - - 0 1"), hashOf("4k3/8/8/8/8/8/8/4K3 b - - 0 1"));
    }

    TEST(HashTest, CastlingRightsAreHashed)
    {
        const std::string all = "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1";
        const std::string none = "r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1";
        EXPECT_NE(hashOf(all), hashOf(none));
        EXPECT_NE(hashOf(all), hashOf("r3k2r/8/8/8/8/8/8/R3K2R w Kkq - 0 1"));
    }

    TEST(HashTest, LostCastlingRightsMatchTheResultingPosition)
    {
        // The king moves : white loses both rights
        Game king("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        ASSERT_TRUE(king.playUciMove("e1f1").has_value());
        EXPECT_EQ(king.getHash(), hashOf("r3k2r/8/8/8/8/8/8/R4K1R b kq - 1 1"));

        // A rook moves : white loses one right
        Game rook("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        ASSERT_TRUE(rook.playUciMove("h1h2").has_value());
        EXPECT_EQ(rook.getHash(), hashOf("r3k2r/8/8/8/8/8/7R/R3K3 b Qkq - 1 1"));

        // A rook is captured on its square : black loses one right
        Game capture("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        ASSERT_TRUE(capture.playUciMove("h1h8").has_value());
        EXPECT_EQ(capture.getHash(), hashOf("r3k2R/8/8/8/8/8/8/R3K3 b Qq - 0 1"));

        // Castling
        Game castle("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        ASSERT_TRUE(castle.playUciMove("e1g1").has_value());
        EXPECT_EQ(castle.getHash(), hashOf("r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1"));
    }

    TEST(HashTest, PromotionsMatchTheResultingPosition)
    {
        Game push("4k3/P7/8/8/8/8/8/4K3 w - - 0 1");
        ASSERT_TRUE(push.playUciMove("a7a8n").has_value());
        EXPECT_EQ(push.getHash(), hashOf("N3k3/8/8/8/8/8/8/4K3 b - - 0 1"));

        Game capture("1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1");
        ASSERT_TRUE(capture.playUciMove("a7b8q").has_value());
        EXPECT_EQ(capture.getHash(), hashOf("1Q2k3/8/8/8/8/8/8/4K3 b - - 0 1"));
    }

    TEST(HashTest, EnPassantIsOnlyHashedWhenTheCaptureIsLegal)
    {
        // A black pawn on d4 can take e3 en passant
        Game possible("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1");
        ASSERT_TRUE(possible.playUciMove("e2e4").has_value());
        EXPECT_EQ(possible.getHash(), hashOf("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1"));
        EXPECT_NE(possible.getHash(), hashOf("4k3/8/8/8/3pP3/8/8/4K3 b - - 0 1"));

        // No black pawn next to e4 : the en passant square doesn't change the position
        Game impossible("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1");
        ASSERT_TRUE(impossible.playUciMove("e2e4").has_value());
        EXPECT_EQ(impossible.getHash(), hashOf("4k3/8/8/8/4P3/8/8/4K3 b - - 0 1"));

        // The capture would expose the black king on the 4th rank : not legal, not hashed
        Game pinned("8/8/8/8/k2p3R/8/4P3/4K3 w - - 0 1");
        ASSERT_TRUE(pinned.playUciMove("e2e4").has_value());
        EXPECT_EQ(pinned.getHash(), hashOf("8/8/8/8/k2pP2R/8/8/4K3 b - - 0 1"));
    }

    TEST(HashTest, EnPassantCaptureMatchesTheResultingPosition)
    {
        Game game("4k3/8/8/8/3p4/8/4P3/4K3 w - - 0 1");
        ASSERT_TRUE(game.playUciMove("e2e4").has_value());
        ASSERT_TRUE(game.playUciMove("d4e3").has_value());
        EXPECT_EQ(game.getHash(), hashOf("4k3/8/8/8/8/4p3/8/4K3 w - - 0 2"));
    }

    // ---------------------------------------------------------------------
    // NULL MOVE
    // ---------------------------------------------------------------------

    // Scenario: passing gives the same position with the other side to move, en passant forgotten.
    TEST(HashTest, NullMoveMatchesThePositionWithTheOtherSideToMove)
    {
        // White just double pushed : black could capture en passant
        Game game("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1");
        SearchStack stack;
        const State initialState = game.m_state;
        const uint64_t initialHash = game.getHash();

        stack.makeNullMove(game);
        game.m_moveList.generateAllMoves(game.m_state);

        const Game expected("4k3/8/8/8/3pP3/8/8/4K3 w - - 1 2");
        compareStates(game.m_state, expected.m_state);
        EXPECT_EQ(game.getHash(), expected.getHash());
        EXPECT_EQ(game.getHash(), game.computeHash());
        EXPECT_EQ(game.m_moveList.size(), expected.m_moveList.size());

        stack.unmakeNullMove(game);
        compareStates(game.m_state, initialState);
        EXPECT_EQ(game.getHash(), initialHash);
    }

    // Scenario: after a null move, the opponent's moves are generated, and the search can go on from there.
    TEST(HashTest, NullMoveThenMovesKeepTheHash)
    {
        Game game("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 10");
        SearchStack stack;

        stack.makeNullMove(game);
        game.m_moveList.generateAllMoves(game.m_state);
        EXPECT_EQ(game.m_state.m_sideToMove, Color::BLACK);

        // Every black reply, and every position below it, keeps a correct hash
        EXPECT_GT(checkHashes(game, stack, 2), 1ULL);

        stack.unmakeNullMove(game);
        EXPECT_EQ(game.m_state.m_sideToMove, Color::WHITE);
        EXPECT_EQ(game.getHash(), game.computeHash());
    }

} // namespace test
