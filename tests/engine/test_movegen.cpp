/**
 * @file      test_movegen.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Unit testing of various legal and illegal moves.
 */

#include "test_utils.h"

namespace test
{
    using namespace engine::core;
    using namespace engine::game;
    using namespace engine::board;

    // ---------------------------------------------------------------------
    // QUIET MOVES (non-capturing moves)
    // ---------------------------------------------------------------------

    // Scenario: White pawn single-step move from initial position (e2 to e3).
    TEST(MoveGen, QuietPawnPush_singleStep_initialPosition)
    {
        Game game{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};
        Move tested{12, 20, MoveType::QUIET, Piece::PAWN}; // e2 -> e3 (single step)

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White pawn double-step move from initial position (e2 to e4).
    TEST(MoveGen, QuietPawnPush_doubleStep_initialPosition)
    {
        Game game{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};
        Move tested{12, 28, MoveType::DOUBLE_PUSH, Piece::PAWN}; // e2 -> e4 (double step)

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White knight moves from initial position (b1 to c3).
    TEST(MoveGen, QuietKnightMove_initialPosition)
    {
        Game game{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};
        Move tested{1, 18, MoveType::QUIET, Piece::KNIGHT}; // b1 -> c3

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White bishop moves along a clear diagonal (bishop at c4 moves to a2).
    TEST(MoveGen, QuietBishopMove_diagonal_openPosition)
    {
        Game game{"k7/8/8/8/2B5/8/8/4K3 w - - 0 1"};        // White bishop at c4, kings at a8 and e1
        Move tested{26, 8, MoveType::QUIET, Piece::BISHOP}; // c4 -> a2

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White rook moves along an open rank (rook at a4 moves to h4).
    TEST(MoveGen, QuietRookMove_horizontal_openPosition)
    {
        Game game{"7k/8/8/8/R7/8/8/4K3 w - - 0 1"};        // White rook at a4, black king at h8, white king at e1
        Move tested{24, 31, MoveType::QUIET, Piece::ROOK}; // a4 -> h4

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White queen moves along a clear diagonal (queen at d4 moves to h8).
    TEST(MoveGen, QuietQueenMove_diagonal_openPosition)
    {
        Game game{"k7/8/8/8/3Q4/8/8/4K3 w - - 0 1"};        // White queen at d4, black king at a8, white king at e1
        Move tested{27, 63, MoveType::QUIET, Piece::QUEEN}; // d4 -> h8

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White king moves one square in an open board (king at e1 moves to e2).
    TEST(MoveGen, QuietKingMove_oneStep_noCheck)
    {
        Game game{"4k3/8/8/8/8/8/8/4K3 w - - 0 1"};       // Only kings on board (black king e8, white king e1)
        Move tested{4, 12, MoveType::QUIET, Piece::KING}; // e1 -> e2

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // ---------------------------------------------------------------------
    // CAPTURE MOVES (capturing an enemy piece)
    // ---------------------------------------------------------------------

    // Scenario: White pawn captures diagonally (pawn at e4 captures enemy pawn at d5).
    TEST(MoveGen, CapturePawn_diagonal)
    {
        Game game{"k7/8/8/3p4/4P3/8/8/4K3 w - - 0 1"};       // White pawn at e4, black pawn at d5
        Move tested{28, 35, MoveType::CAPTURE, Piece::PAWN}; // e4 -> d5

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White knight captures in L-shape (knight at d4 captures enemy pawn at e6).
    TEST(MoveGen, CaptureKnight_LShape)
    {
        Game game{"k7/8/4p3/8/3N4/8/8/4K3 w - - 0 1"};         // White knight at d4, black pawn at e6
        Move tested{27, 44, MoveType::CAPTURE, Piece::KNIGHT}; // d4 -> e6

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White bishop captures along a diagonal (bishop at c4 captures enemy knight at f1).
    TEST(MoveGen, CaptureBishop_diagonal)
    {
        Game game{"k7/8/8/8/2B5/8/8/4Kn2 w - - 0 1"};         // White bishop at c4, black knight at f1
        Move tested{26, 5, MoveType::CAPTURE, Piece::BISHOP}; // c4 -> f1

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White rook captures along a rank (rook at a4 captures enemy knight at e4).
    TEST(MoveGen, CaptureRook_horizontal)
    {
        Game game{"7k/8/8/8/R3n3/8/8/4K3 w - - 0 1"};        // White rook at a4, black knight at e4
        Move tested{24, 28, MoveType::CAPTURE, Piece::ROOK}; // a4 -> e4

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White queen captures along a diagonal (queen at d4 captures enemy bishop at h8).
    TEST(MoveGen, CaptureQueen_diagonal)
    {
        Game game{"k6b/8/8/8/3Q4/8/8/4K3 w - - 0 1"};         // White queen at d4, black bishop at h8
        Move tested{27, 63, MoveType::CAPTURE, Piece::QUEEN}; // d4 -> h8

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White king captures an adjacent enemy piece (king at e1 captures enemy knight at d2).
    TEST(MoveGen, CaptureKing_adjacent)
    {
        Game game{"k7/8/8/8/8/8/3n4/4K3 w - - 0 1"};        // White king at e1, black knight at d2
        Move tested{4, 11, MoveType::CAPTURE, Piece::KING}; // e1 -> d2

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // ---------------------------------------------------------------------
    // CASTLING MOVES (special king-rook moves)
    // ---------------------------------------------------------------------

    // Scenario: White can castle king side (no pieces between and not in check).
    TEST(MoveGen, Castling_WhiteKingSide_allowed)
    {
        // White to move, white king at e1, rooks at a1/h1, KQkq available (FEN_2 defines this position)
        Game game{FEN_2};
        Move tested{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE}; // White O-O: e1 -> g1

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White can castle queen side (no pieces between and not in check).
    TEST(MoveGen, Castling_WhiteQueenSide_allowed)
    {
        Game game{FEN_2}; // Same position as above, white can also castle long
        Move tested{4, 2, MoveType::CASTLE, Piece::KING, Castling::WHITE_QUEEN_SIDE}; // White O-O-O: e1 -> c1

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: Black can castle king side (no pieces between and not in check, black to move).
    TEST(MoveGen, Castling_BlackKingSide_allowed)
    {
        // Use FEN_2 position but set black to move (black king at e8, rooks at a8/h8, rights kq).
        Game game{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1"};
        Move tested{60, 62, MoveType::CASTLE, Piece::KING, Castling::BLACK_KING_SIDE}; // Black O-O: e8 -> g8

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: Black can castle queen side (no pieces between and not in check, black to move).
    TEST(MoveGen, Castling_BlackQueenSide_allowed)
    {
        Game game{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1"};
        Move tested{60, 58, MoveType::CASTLE, Piece::KING, Castling::BLACK_QUEEN_SIDE}; // Black O-O-O: e8 -> c8

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: White king side castling is disallowed when the king is in check.
    TEST(MoveGen, Castling_WhiteKingSide_disallowed_inCheck)
    {
        // White king at e1 is in check from a black rook on e2; castling should not appear.
        // White rook h1, white king e1 (K rights), black rook e2 giving check
        Game game{"4k3/8/8/8/8/8/4r3/4K2R w K - 0 1"};
        Move tested{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE}; // e1 -> g1 attempt

        EXPECT_FALSE(game.m_moveList.contains(tested));
    }

    // Scenario: White king side castling is disallowed when a square on the path is under attack.
    TEST(MoveGen, Castling_WhiteKingSide_disallowed_pathAttacked)
    {
        // White king at e1, rook at h1, not in check, but black rook on f3 attacks f1 (the path).
        // f1 (path square) is attacked by black rook at f3
        Game game{"4k3/8/8/8/8/5r2/8/4K2R w K - 0 1"};
        Move tested{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE};

        EXPECT_FALSE(game.m_moveList.contains(tested));
    }

    // Scenario: White king side castling is disallowed when pieces are blocking the path (initial position).
    TEST(MoveGen, Castling_WhiteKingSide_disallowed_blocked)
    {
        // Initial position: pieces between king and rook
        Game game{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};
        Move tested{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE};

        EXPECT_FALSE(game.m_moveList.contains(tested));
    }

    // ---------------------------------------------------------------------
    // EN PASSANT MOVES (special pawn captures)
    // ---------------------------------------------------------------------

    // Scenario: White pawn performs en passant capture to the right (white pawn at g5 captures black pawn en passant on
    // h6).
    TEST(MoveGen, EnPassant_WhitePawn_captureRight)
    {
        // Position after black pawn moved from h7 to h5 (en passant target h6, white pawn at g5 ready).
        // White pawn g5, black pawn h5, ep target h6
        Game game{"k7/8/8/6Pp/8/8/8/K7 w - h6 0 1"};
        Move tested{38, 47, MoveType::EN_PASSANT, Piece::PAWN}; // g5 -> h6 en passant

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // Scenario: Black pawn performs en passant capture to the left (black pawn at c4 captures white pawn en passant on
    // d3).
    TEST(MoveGen, EnPassant_BlackPawn_captureLeft)
    {
        // Position after white pawn moved from d2 to d4 (en passant target d3, black pawn at c4 ready).
        // Black pawn c4, white pawn d4, ep target d3
        Game game{"k7/8/8/8/2pP4/8/8/K7 b - d3 0 1"};
        Move tested{26, 19, MoveType::EN_PASSANT, Piece::PAWN}; // c4 -> d3 en passant

        EXPECT_TRUE(game.m_moveList.contains(tested));
    }

    // ---------------------------------------------------------------------
    // PROMOTION MOVES (pawn reaching last rank)
    // ---------------------------------------------------------------------

    // Scenario: White pawn promotion on reaching the last rank without capture (e7 to e8 = Q/R/B/N).
    TEST(MoveGen, Promotion_WhitePawn_noCapture)
    {
        Game game{"k7/4P3/8/8/8/8/8/7K w - - 0 1"}; // White pawn at e7, e8 empty

        // Test that all promotion pieces are available
        Move promoKnight{52, 60, MoveType::QUIET, Piece::PAWN};
        promoKnight.setPromotionPiece(Piece::KNIGHT);

        Move promoBishop{52, 60, MoveType::QUIET, Piece::PAWN};
        promoBishop.setPromotionPiece(Piece::BISHOP);

        Move promoRook{52, 60, MoveType::QUIET, Piece::PAWN};
        promoRook.setPromotionPiece(Piece::ROOK);

        Move promoQueen{52, 60, MoveType::QUIET, Piece::PAWN};
        promoQueen.setPromotionPiece(Piece::QUEEN);

        EXPECT_TRUE(game.m_moveList.contains(promoKnight));
        EXPECT_TRUE(game.m_moveList.contains(promoBishop));
        EXPECT_TRUE(game.m_moveList.contains(promoRook));
        EXPECT_TRUE(game.m_moveList.contains(promoQueen));
    }

    // Scenario: White pawn promotion with capture (pawn at g7 captures rook at h8 and promotes).
    TEST(MoveGen, Promotion_WhitePawn_capture)
    {
        Game game{"k6r/6P1/8/8/8/8/8/6K1 w - - 0 1"}; // White pawn at g7, black rook at h8

        // Test a couple of promotion outcomes on capture
        Move promoQueen{54, 63, MoveType::CAPTURE, Piece::PAWN};
        promoQueen.setPromotionPiece(Piece::QUEEN); // g7 -> h8=Q

        Move promoKnight{54, 63, MoveType::CAPTURE, Piece::PAWN};
        promoKnight.setPromotionPiece(Piece::KNIGHT); // g7 -> h8=N

        EXPECT_TRUE(game.m_moveList.contains(promoQueen));
        EXPECT_TRUE(game.m_moveList.contains(promoKnight));
    }

    // Scenario: Black pawn promotion on reaching the last rank without capture (e2 to e1 = Q/R/B/N).
    TEST(MoveGen, Promotion_BlackPawn_noCapture)
    {
        Game game{"4k3/8/8/8/8/8/4p3/7K b - - 0 1"}; // Black pawn at e2, e1 empty

        Move promoQueen{12, 4, MoveType::QUIET, Piece::PAWN};
        promoQueen.setPromotionPiece(Piece::QUEEN); // e2 -> e1=Q

        Move promoRook{12, 4, MoveType::QUIET, Piece::PAWN};
        promoRook.setPromotionPiece(Piece::ROOK); // e2 -> e1=R

        Move promoBishop{12, 4, MoveType::QUIET, Piece::PAWN};
        promoBishop.setPromotionPiece(Piece::BISHOP); // e2 -> e1=B

        Move promoKnight{12, 4, MoveType::QUIET, Piece::PAWN};
        promoKnight.setPromotionPiece(Piece::KNIGHT); // e2 -> e1=N

        EXPECT_TRUE(game.m_moveList.contains(promoQueen));
        EXPECT_TRUE(game.m_moveList.contains(promoRook));
        EXPECT_TRUE(game.m_moveList.contains(promoBishop));
        EXPECT_TRUE(game.m_moveList.contains(promoKnight));
    }

    // Scenario: Black pawn promotion with capture (pawn at b2 captures knight at a1 and promotes).
    TEST(MoveGen, Promotion_BlackPawn_capture)
    {
        Game game{"4k3/8/8/8/8/8/1p6/N6K b - - 0 1"}; // Black pawn at b2, white knight at a1

        Move promoQueen{9, 0, MoveType::CAPTURE, Piece::PAWN};
        promoQueen.setPromotionPiece(Piece::QUEEN); // b2 -> a1=Q

        Move promoKnight{9, 0, MoveType::CAPTURE, Piece::PAWN};
        promoKnight.setPromotionPiece(Piece::KNIGHT); // b2 -> a1=N

        EXPECT_TRUE(game.m_moveList.contains(promoQueen));
        EXPECT_TRUE(game.m_moveList.contains(promoKnight));
    }

    // ---------------------------------------------------------------------
    // ILLEGAL MOVES (moves that should NOT appear in the legal move list)
    // ---------------------------------------------------------------------

    // Scenario: A pinned white pawn cannot move as it would expose its king to check (pawn at e2 pinned by rook on e8).
    TEST(MoveGen, IllegalMove_PinnedPawn)
    {
        // White pawn at e2, white king d2, black rook h2 pinning the pawn
        Game game{"k7/8/8/8/8/8/3KP2r/8 w - - 0 1"};

        Move testedPush{12, 20, MoveType::QUIET, Piece::PAWN};         // e2 -> e3 (would expose king)
        Move testedDouble{12, 28, MoveType::DOUBLE_PUSH, Piece::PAWN}; // e2 -> e4 (would expose king)

        EXPECT_FALSE(game.m_moveList.contains(testedPush));
        EXPECT_FALSE(game.m_moveList.contains(testedDouble));
    }

    // Scenario: A knight move that does not block check is illegal when the king is in check (white king in check from
    // a rook, knight moves away).
    TEST(MoveGen, IllegalMove_KnightIgnoresCheck)
    {
        Game game{"k3r3/8/8/8/8/8/8/4K1N1 w - - 0 1"};      // White king e1 in check by black rook e8, white knight g1
        Move tested{6, 23, MoveType::QUIET, Piece::KNIGHT}; // Knight g1 -> h3 (does not block or capture the rook)

        EXPECT_FALSE(game.m_moveList.contains(tested));
    }

    // Scenario : king adjacency (illegal king moves next to enemy king)
    TEST(MoveGen, KingCannotBecomeAdjacent)
    {
        // White to move : only h1-g1 must be legal
        Game game1{"8/8/8/8/8/7k/8/7K w - - 0 1"};

        EXPECT_TRUE(game1.m_moveList.contains(Move{7, 6, MoveType::QUIET, Piece::KING}));   // h1-g1
        EXPECT_FALSE(game1.m_moveList.contains(Move{7, 15, MoveType::QUIET, Piece::KING})); // h1-h2
        EXPECT_FALSE(game1.m_moveList.contains(Move{7, 14, MoveType::QUIET, Piece::KING})); // h1-g2

        // Black to move : a6-a5 and a6-b5 must be absent
        Game game2{"8/8/k7/8/K7/8/8/8 b - - 0 1"};

        EXPECT_FALSE(game2.m_moveList.contains(Move{40, 32, MoveType::QUIET, Piece::KING})); // a6-a5
        EXPECT_FALSE(game2.m_moveList.contains(Move{40, 33, MoveType::QUIET, Piece::KING})); // a6-b5
    }

    // Scenario : castling - king’s path square under attack
    TEST(MoveGen, CastlingThroughAttackedSquareFiltered)
    {
        // White : black bishop on c4 attacks f1  →  O-O must be filtered out
        Game whitePos{"4k3/8/8/8/2b5/8/8/R3K2R w KQ - 0 1"};

        EXPECT_TRUE(
            whitePos.m_moveList.contains(Move{4, 2, MoveType::CASTLE, Piece::KING, Castling::WHITE_QUEEN_SIDE}));
        EXPECT_FALSE(
            whitePos.m_moveList.contains(Move{4, 6, MoveType::CASTLE, Piece::KING, Castling::WHITE_KING_SIDE}));

        // Black : white bishop on c5 attacks f8  →  O-O must be filtered out
        Game blackPos{"r3k2r/8/8/2B5/8/8/8/7K b kq - 0 1"};

        EXPECT_TRUE(
            blackPos.m_moveList.contains(Move{60, 58, MoveType::CASTLE, Piece::KING, Castling::BLACK_QUEEN_SIDE}));
        EXPECT_FALSE(
            blackPos.m_moveList.contains(Move{60, 62, MoveType::CASTLE, Piece::KING, Castling::BLACK_KING_SIDE}));
    }

    // Scenario : en passant – illegal if it exposes own king
    TEST(MoveGen, IllegalEnPassantThatExposesKing)
    {
        // e5xd6 e.p. would open the e-file and leave the white king in check
        Game game{"r3k2r/8/8/4P3/8/8/4K3/3q4 w kq d6 0 2"};

        EXPECT_FALSE(game.m_moveList.contains(Move{36, 43, MoveType::EN_PASSANT, Piece::PAWN})); // e5-d6 e.p.
    }

    // Scenario : pinned pieces – rook may slide on file but not leave it
    TEST(MoveGen, PinnedPieceCannotLeaveLine)
    {
        Game game{"4r3/k7/8/8/8/8/4R3/4K3 w - - 0 1"};

        EXPECT_TRUE(game.m_moveList.contains(Move{12, 20, MoveType::QUIET, Piece::ROOK}));  // e2-e3 allowed
        EXPECT_FALSE(game.m_moveList.contains(Move{12, 11, MoveType::QUIET, Piece::ROOK})); // e2-d2 illegal
        EXPECT_FALSE(game.m_moveList.contains(Move{12, 13, MoveType::QUIET, Piece::ROOK})); // e2-f2 illegal
    }

    // Scenario : promotion – pawn must promote, plain push disallowed
    TEST(MoveGen, PawnMustPromoteOnLastRank)
    {
        Game game{"7k/6P1/8/8/8/8/8/7K w - - 0 1"}; // pawn g7

        // Quiet non-promoting push must be absent
        EXPECT_FALSE(game.m_moveList.contains(Move{54, 62, MoveType::QUIET, Piece::PAWN}));

        // All four standard promotions must be present
        Move promoQ{54, 62, MoveType::QUIET, Piece::PAWN};
        promoQ.setPromotionPiece(Piece::QUEEN);

        Move promoR{54, 62, MoveType::QUIET, Piece::PAWN};
        promoR.setPromotionPiece(Piece::ROOK);

        Move promoB{54, 62, MoveType::QUIET, Piece::PAWN};
        promoB.setPromotionPiece(Piece::BISHOP);

        Move promoN{54, 62, MoveType::QUIET, Piece::PAWN};
        promoN.setPromotionPiece(Piece::KNIGHT);

        EXPECT_TRUE(game.m_moveList.contains(promoQ));
        EXPECT_TRUE(game.m_moveList.contains(promoR));
        EXPECT_TRUE(game.m_moveList.contains(promoB));
        EXPECT_TRUE(game.m_moveList.contains(promoN));
    }

    // Scenario : a pinned bishop can only move on the pinned diagonal
    TEST(MoveGen, IllegalMove_PinnedBishopDiagonal)
    {
        Game game{"k7/8/5q2/4B3/3K4/8/8/8 w - - 0 1"};

        Move allowedCapture{36, 45, MoveType::CAPTURE, Piece::BISHOP}; // e5 -> f6
        Move illegalC3{36, 18, MoveType::QUIET, Piece::BISHOP};        // e5 -> c3
        Move illegalG7{36, 54, MoveType::QUIET, Piece::BISHOP};        // e5 -> g7

        EXPECT_TRUE(game.m_moveList.contains(allowedCapture));
        EXPECT_FALSE(game.m_moveList.contains(illegalC3));
        EXPECT_FALSE(game.m_moveList.contains(illegalG7));
    }

    // Scenario : a pinned bishop can only move on the pinned file/rank
    TEST(MoveGen, IllegalMove_PinnedRookVertical)
    {
        Game game{"3q3k/8/8/8/3R4/8/3K4/8 w - - 0 1"};

        Move toD3{27, 19, MoveType::QUIET, Piece::ROOK};
        Move toD5{27, 35, MoveType::QUIET, Piece::ROOK};
        Move toD6{27, 43, MoveType::QUIET, Piece::ROOK};
        Move toD7{27, 51, MoveType::QUIET, Piece::ROOK};
        Move captureD8{27, 59, MoveType::CAPTURE, Piece::ROOK};
        Move illegalC4{27, 26, MoveType::QUIET, Piece::ROOK};
        Move illegalE4{27, 28, MoveType::QUIET, Piece::ROOK};

        EXPECT_TRUE(game.m_moveList.contains(toD3));
        EXPECT_TRUE(game.m_moveList.contains(toD5));
        EXPECT_TRUE(game.m_moveList.contains(toD6));
        EXPECT_TRUE(game.m_moveList.contains(toD7));
        EXPECT_TRUE(game.m_moveList.contains(captureD8));
        EXPECT_FALSE(game.m_moveList.contains(illegalC4));
        EXPECT_FALSE(game.m_moveList.contains(illegalE4));
    }

    // Scenario : a rank pinned queen can only move on the pinned rank
    TEST(MoveGen, IllegalMove_PinnedQueenHorizontal)
    {
        Game game{"7k/8/8/8/r3Q1K1/8/8/8 w - - 0 1"};

        Move toF4{28, 29, MoveType::QUIET, Piece::QUEEN};
        Move toD4{28, 27, MoveType::QUIET, Piece::QUEEN};
        Move toC4{28, 26, MoveType::QUIET, Piece::QUEEN};
        Move toB4{28, 25, MoveType::QUIET, Piece::QUEEN};
        Move captureA4{28, 24, MoveType::CAPTURE, Piece::QUEEN};
        Move illegalE5{28, 36, MoveType::QUIET, Piece::QUEEN};
        Move illegalE3{28, 20, MoveType::QUIET, Piece::QUEEN};
        Move illegalF5{28, 37, MoveType::QUIET, Piece::QUEEN};

        EXPECT_TRUE(game.m_moveList.contains(toF4));
        EXPECT_TRUE(game.m_moveList.contains(toD4));
        EXPECT_TRUE(game.m_moveList.contains(toC4));
        EXPECT_TRUE(game.m_moveList.contains(toB4));
        EXPECT_TRUE(game.m_moveList.contains(captureA4));
        EXPECT_FALSE(game.m_moveList.contains(illegalE5));
        EXPECT_FALSE(game.m_moveList.contains(illegalE3));
        EXPECT_FALSE(game.m_moveList.contains(illegalF5));
    }

    // Scenario : In double check, only king can move
    TEST(MoveGen, IllegalMove_DoubleCheckOnlyKingMoves)
    {
        Game game{"4r2k/8/8/8/7b/8/P7/4K3 w - - 0 1"};

        Move illegalA3{8, 16, MoveType::QUIET, Piece::PAWN};
        Move illegalA4{8, 24, MoveType::DOUBLE_PUSH, Piece::PAWN};

        EXPECT_FALSE(game.m_moveList.contains(illegalA3));
        EXPECT_FALSE(game.m_moveList.contains(illegalA4));
    }

    // Check that when king is in check, only moves removing the check are generated
    TEST(MoveGen, BlockingMove_BishopBlocksVerticalCheck)
    {
        Game game{"4r2k/8/8/8/8/3B4/8/4K3 w - - 0 1"};

        Move blockMove{19, 28, MoveType::QUIET, Piece::BISHOP};   // d3 -> e4
        Move illegalSide{19, 26, MoveType::QUIET, Piece::BISHOP}; // d3 -> c4

        EXPECT_TRUE(game.m_moveList.contains(blockMove));
        EXPECT_FALSE(game.m_moveList.contains(illegalSide));
    }

    // Scenario : pinned knight cannot move
    TEST(MoveGen, IllegalMove_PinnedKnight)
    {
        Game game{"4r2k/8/8/8/8/8/4N3/4K3 w - - 0 1"};

        Move g3{12, 22, MoveType::QUIET, Piece::KNIGHT}; // e2 -> g3
        Move f4{12, 21, MoveType::QUIET, Piece::KNIGHT}; // e2 -> f4
        Move g1{12, 14, MoveType::QUIET, Piece::KNIGHT}; // e2 -> g1

        EXPECT_FALSE(game.m_moveList.contains(g3));
        EXPECT_FALSE(game.m_moveList.contains(f4));
        EXPECT_FALSE(game.m_moveList.contains(g1));
    }

    // Scenario : pinned between 2 aligned enemy pieces rook can only capture first
    TEST(MoveGen, IllegalMove_PinnedRookWithXRay)
    {
        Game game{"3r3k/3q4/8/8/3R4/8/3K4/8 w - - 0 1"};

        Move captureQueen{27, 51, MoveType::CAPTURE, Piece::ROOK};         // d4 -> d7
        Move illegalCaptureSecond{27, 59, MoveType::CAPTURE, Piece::ROOK}; // d4 -> d8

        EXPECT_TRUE(game.m_moveList.contains(captureQueen));
        EXPECT_FALSE(game.m_moveList.contains(illegalCaptureSecond));
    }

    // Scenario : pinned rook can't go behind the king
    TEST(MoveGen, IllegalMove_PinnedRookBehindKing)
    {
        Game game{"3q3k/8/8/8/3R4/3K4/8/8 w - - 0 1"};
        Move illegalDownOne{27, 19, MoveType::QUIET, Piece::ROOK};  // d4 -> d3 (occupé par le roi)
        Move illegalDownTwo{27, 11, MoveType::QUIET, Piece::ROOK};  // d4 -> d2
        Move illegalDownThree{27, 3, MoveType::QUIET, Piece::ROOK}; // d4 -> d1
        EXPECT_FALSE(game.m_moveList.contains(illegalDownOne));
        EXPECT_FALSE(game.m_moveList.contains(illegalDownTwo));
        EXPECT_FALSE(game.m_moveList.contains(illegalDownThree));
    }

    // Scenario : pinned bishop can't go behind the king
    TEST(MoveGen, IllegalMove_PinnedBishopBehindKing)
    {
        Game game{"8/8/8/8/4B3/3K4/2q5/k7 w - - 0 1"};

        Move toF5{28, 37, MoveType::QUIET, Piece::BISHOP}; // e4 -> f5
        Move toG6{28, 46, MoveType::QUIET, Piece::BISHOP}; // e4 -> g6
        Move toH7{28, 55, MoveType::QUIET, Piece::BISHOP}; // e4 -> h7
        Move toC2{28, 10, MoveType::QUIET, Piece::BISHOP}; // e4 -> c2
        Move toG2{28, 14, MoveType::QUIET, Piece::BISHOP}; // e4 -> g2

        EXPECT_FALSE(game.m_moveList.contains(toF5));
        EXPECT_FALSE(game.m_moveList.contains(toG6));
        EXPECT_FALSE(game.m_moveList.contains(toH7));
        EXPECT_FALSE(game.m_moveList.contains(toC2));
        EXPECT_FALSE(game.m_moveList.contains(toG2));
    }

    // ---------------------------------------------------------------------
    // CHECKMATE DETECTION
    // ---------------------------------------------------------------------

    // Scenario: Fool's mate position loaded from FEN, white is checkmated.
    TEST(MoveGen, Checkmate_FoolsMate_fromFen)
    {
        Game game{"rnb1kbnr/pppp1ppp/8/4p3/6Pq/5P2/PPPPP2P/RNBQKBNR w KQkq - 1 3"};

        EXPECT_TRUE(game.m_state.m_isChecked);
        EXPECT_EQ(game.m_moveList.size(), 0);
        EXPECT_TRUE(game.m_state.m_isCheckMate);
    }

    // Scenario: Fool's mate played move by move, white is checkmated after Qh4#.
    TEST(MoveGen, Checkmate_FoolsMate_playedMoves)
    {
        Game game{};

        const std::array<Move, 4> moves = {
            Move{13, 21, MoveType::QUIET,       Piece::PAWN }, // f2 -> f3
            Move{52, 36, MoveType::DOUBLE_PUSH, Piece::PAWN }, // e7 -> e5
            Move{14, 30, MoveType::DOUBLE_PUSH, Piece::PAWN }, // g2 -> g4
            Move{59, 31, MoveType::QUIET,       Piece::QUEEN}, // d8 -> h4
        };

        for (const Move& move : moves)
        {
            ASSERT_TRUE(game.m_moveList.contains(move));
            game.makeMove(move);
            game.m_moveList.generateAllMoves(game.m_state);
        }

        EXPECT_TRUE(game.m_state.m_isChecked);
        EXPECT_TRUE(game.m_state.m_isCheckMate);
    }

    // Scenario: Check that is not a mate (king can escape).
    TEST(MoveGen, Check_notCheckmate)
    {
        Game game{"4k3/8/8/8/8/8/8/r3K3 w - - 0 1"};

        EXPECT_TRUE(game.m_state.m_isChecked);
        EXPECT_FALSE(game.m_state.m_isCheckMate);
    }

    // ---------------------------------------------------------------------
    // CHECK STATE (computed without generating the moves)
    // ---------------------------------------------------------------------

    // Scenario: computeCheckState finds the same checks as the move generation, for every kind of checker.
    TEST(MoveGen, CheckState_matchesTheMoveGeneration)
    {
        const char* fens[] = {
            "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // No check
            "4k3/8/8/8/8/8/3p4/4K3 w - - 0 1",                          // Pawn
            "4k3/8/8/8/8/5n2/8/4K3 w - - 0 1",                          // Knight
            "4k3/8/8/8/1b6/8/8/4K3 w - - 0 1",                          // Bishop
            "4k3/8/8/8/8/8/8/r3K3 w - - 0 1",                           // Rook
            "4k3/4q3/8/8/8/8/8/4K3 w - - 0 1",                          // Queen, from afar
            "4k3/4r3/8/8/8/5n2/8/4K3 w - - 0 1",                        // Double check
            "4k3/4r3/8/8/8/8/4P3/4K3 w - - 0 1",                        // Blocked : no check
            "4K3/8/8/8/8/8/8/4k2R b - - 0 1",                           // Black in check
        };

        for (const char* fen : fens)
        {
            Game game{fen};
            State state = game.m_state;
            state.m_isChecked = !state.m_isChecked;
            state.m_isDoubleChecked = !state.m_isDoubleChecked;

            state.computeCheckState();

            EXPECT_EQ(state.m_isChecked, game.m_state.m_isChecked) << fen;
            EXPECT_EQ(state.m_isDoubleChecked, game.m_state.m_isDoubleChecked) << fen;
        }
    }
    // ---------------------------------------------------------------------
    // CAPTURES ONLY (the quiescence search's generation)
    // ---------------------------------------------------------------------

    /**
     * @brief Explore every position up to a depth, checking at each node not in check that generateCaptures()
     * gives exactly the captures and promotions of generateAllMoves(), in the same order.
     *
     * @return the number of checked positions
     */
    int checkCaptures(Game& game, SearchStack& stack, int depth)
    {
        int checked = 0;
        if (!game.m_state.m_isChecked)
        {
            std::vector<Move> expected;
            for (const Move& move : game.m_moveList)
            {
                const MoveType type = move.getMoveType();
                if (type == MoveType::CAPTURE || type == MoveType::EN_PASSANT || move.isPromotion())
                {
                    expected.push_back(move);
                }
            }

            MoveList captures;
            captures.generateCaptures(game.m_state);
            EXPECT_EQ(std::vector<Move>(captures.begin(), captures.end()), expected) << game.toFen();
            game.m_moveList.generateAllMoves(game.m_state); // generateCaptures() recomputed the state's masks
            checked++;
        }

        if (depth == 0)
        {
            return checked;
        }

        const MoveList moves = game.m_moveList;
        for (const Move& move : moves)
        {
            stack.makeMove(game, move);
            game.m_moveList.generateAllMoves(game.m_state);
            checked += checkCaptures(game, stack, depth - 1);
            stack.unmakeMove(game, move);
        }
        return checked;
    }

    // Scenario: the captures-only generation matches the full generation, on positions with every kind of capture,
    // en passant and promotion (quiet ones included).
    TEST(MoveGen, CapturesOnly_matchTheFullGeneration)
    {
        for (const std::string& fen : {FEN_1, FEN_2, FEN_3, FEN_4, FEN_5})
        {
            Game game{fen};
            SearchStack stack;
            EXPECT_GT(checkCaptures(game, stack, 3), 0) << fen;
        }
    }

} // namespace test
