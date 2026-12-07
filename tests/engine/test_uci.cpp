/**
 * @file      test_uci.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the moves conversion from and to UCI notation.
 */

#include "test_utils.h"

namespace test
{
    using namespace engine::core;
    using namespace engine::game;
    using namespace engine::board;

    // Scenario: export of quiet, castling and promotion moves.
    TEST(UciTest, MoveToUci)
    {
        EXPECT_EQ((Move{12, 28, MoveType::DOUBLE_PUSH, Piece::PAWN}.toUci()), "e2e4");
        EXPECT_EQ((Move{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE}.toUci()), "e1g1");

        Move promotion{52, 60, MoveType::QUIET, Piece::PAWN};
        promotion.setPromotionPiece(Piece::QUEEN);
        EXPECT_EQ(promotion.toUci(), "e7e8q");

        promotion.setPromotionPiece(Piece::KNIGHT);
        EXPECT_EQ(promotion.toUci(), "e7e8n");
    }

    // Scenario: every legal move survives a round trip through the UCI notation.
    TEST(UciTest, RoundTripOnEveryLegalMove)
    {
        for (const std::string& fen : {FEN_1, FEN_2, FEN_3, FEN_4, FEN_5, FEN_6})
        {
            const Game game{fen};

            for (const Move& move : game.m_moveList)
            {
                std::expected<Move, std::string> parsed = game.parseUciMove(move.toUci());

                ASSERT_TRUE(parsed.has_value()) << fen << " : " << move.toUci() << " : " << parsed.error();
                EXPECT_EQ(parsed.value(), move) << fen << " : " << move.toUci();
            }
        }
    }

    // Scenario: the parsed move holds the move type and the requested promotion piece.
    TEST(UciTest, ParseSpecialMoves)
    {
        const Game castling{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};
        std::expected<Move, std::string> move = castling.parseUciMove("e1c1");
        ASSERT_TRUE(move.has_value());
        EXPECT_EQ(move->getMoveType(), MoveType::CASTLE);
        EXPECT_EQ(move->getCastlingType(), Castling::WHITE_QUEEN_SIDE);

        const Game enPassant{"4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2"};
        move = enPassant.parseUciMove("e5d6");
        ASSERT_TRUE(move.has_value());
        EXPECT_EQ(move->getMoveType(), MoveType::EN_PASSANT);

        const Game promotion{"3rk3/4P3/8/8/8/8/8/4K3 w - - 0 1"};
        move = promotion.parseUciMove("e7d8r");
        ASSERT_TRUE(move.has_value());
        EXPECT_EQ(move->getMoveType(), MoveType::CAPTURE);
        EXPECT_EQ(move->getPromotionPiece(), Piece::ROOK);
    }

    // Scenario: malformed or illegal inputs are rejected.
    TEST(UciTest, ParseInvalidInputs)
    {
        const Game game{};

        EXPECT_FALSE(game.parseUciMove("").has_value());       // empty
        EXPECT_FALSE(game.parseUciMove("e2e").has_value());    // too short
        EXPECT_FALSE(game.parseUciMove("e2e4qq").has_value()); // too long
        EXPECT_FALSE(game.parseUciMove("z9e4").has_value());   // unknown square
        EXPECT_FALSE(game.parseUciMove("e2e5").has_value());   // illegal move
        EXPECT_FALSE(game.parseUciMove("e7e5").has_value());   // not the side to move
        EXPECT_FALSE(game.parseUciMove("e2e4q").has_value());  // not a promotion

        const Game promotion{"4k3/1P6/8/8/8/8/8/4K3 w - - 0 1"};

        EXPECT_FALSE(promotion.parseUciMove("b7b8").has_value());  // missing promotion piece
        EXPECT_FALSE(promotion.parseUciMove("b7b8k").has_value()); // promotion to a king
        EXPECT_FALSE(promotion.parseUciMove("b7b8p").has_value()); // promotion to a pawn
        EXPECT_FALSE(promotion.parseUciMove("b7b8Q").has_value()); // uppercase promotion piece
        EXPECT_TRUE(promotion.parseUciMove("b7b8q").has_value());
    }

    // Scenario: playing an invalid UCI move leaves the game untouched.
    TEST(UciTest, PlayInvalidMoveKeepsGame)
    {
        Game game{};

        EXPECT_FALSE(game.playUciMove("e2e5").has_value());
        EXPECT_EQ(game.toFen(), START_FEN);
        EXPECT_TRUE(game.getHistory().empty());
    }
} // namespace test
