/**
 * @file      evaluation.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Static evaluation implementation : material and piece-square tables (PeSTO), pieces (bishop pair, rooks
 * on open files, mobility) and king safety.
 */

#include "engine/search/evaluation.h"

#include <algorithm>
#include <array>
#include <bit>

#include "engine/board/attacks.h"
#include "engine/board/mask.h"

namespace engine::search
{
    using namespace engine::core;

    namespace
    {
        using Table = std::array<int, 64>;

        // Piece values in the end game (PIECE_VALUES in the middle game)
        constexpr std::array<int, Piece::N_PIECES> EG_VALUE = {94, 281, 297, 512, 936, 0};

        // Weight of each piece in the game phase : 24 with every piece on the board, 0 with only pawns and kings
        constexpr std::array<int, Piece::N_PIECES> PHASE_WEIGHT = {0, 1, 1, 2, 4, 0};
        constexpr int MAX_PHASE = 24;

        /**
         * @struct Score
         * @brief A middle game and an end game value, blended by the game phase at the end.
         */
        struct Score
        {
            int mg = 0;
            int eg = 0;

            constexpr Score& operator+=(const Score& other) noexcept
            {
                mg += other.mg;
                eg += other.eg;
                return *this;
            }

            constexpr Score operator*(int factor) const noexcept
            {
                return {mg * factor, eg * factor};
            }
        };

        // Pieces
        constexpr Score BISHOP_PAIR = {30, 50};
        constexpr Score ROOK_OPEN_FILE = {25, 10};     // No pawn on the rook's file
        constexpr Score ROOK_SEMI_OPEN_FILE = {12, 5}; // Only enemy pawns on the rook's file

        // Mobility : per square a piece can go to (not occupied by its side, not attacked by enemy pawns),
        // above or below a typical number of squares
        constexpr std::array<Score, Piece::N_PIECES> MOBILITY = {
            Score{0, 0},
            Score{4, 4},
            Score{5, 5},
            Score{2, 4},
            Score{1, 2},
            Score{0, 0},
        };
        constexpr std::array<int, Piece::N_PIECES> MOBILITY_BASE = {0, 4, 7, 7, 14, 0};

        // King safety : pawns sheltering the castled king (middle game), and attacks on the squares around it
        constexpr int PAWN_SHIELD_NEAR = 10; // Pawn just in front of the king, or diagonally
        constexpr int PAWN_SHIELD_FAR = 5;   // One square further
        constexpr std::array<int, Piece::N_PIECES> KING_ATTACK_WEIGHT = {0, 2, 2, 3, 5, 0};
        constexpr int KING_DANGER_MAX = 500;

        constexpr uint64_t FILE_A_BB = 0x0101010101010101ULL;

        /**
         * @brief The squares of a file.
         */
        constexpr uint64_t fileMask(int file) noexcept
        {
            return FILE_A_BB << file;
        }

        /**
         * @brief The squares of the files next to a file.
         */
        constexpr uint64_t adjacentFilesMask(int file) noexcept
        {
            return (file > 0 ? fileMask(file - 1) : 0) | (file < 7 ? fileMask(file + 1) : 0);
        }

        /**
         * @brief The squares attacked by a color's pawns.
         */
        constexpr uint64_t pawnAttacks(Color color, uint64_t pawns) noexcept
        {
            const uint64_t notFileA = ~fileMask(0);
            const uint64_t notFileH = ~fileMask(7);

            return color == Color::WHITE ? ((pawns & notFileA) << 7) | ((pawns & notFileH) << 9)
                                         : ((pawns & notFileH) >> 7) | ((pawns & notFileA) >> 9);
        }

        // clang-format off
        // Piece-square tables, from white's point of view, the first row being the 8th rank (a8 ... h8)
        constexpr Table MG_PAWN = {
              0,   0,   0,   0,   0,   0,  0,   0,
             98, 134,  61,  95,  68, 126, 34, -11,
             -6,   7,  26,  31,  65,  56, 25, -20,
            -14,  13,   6,  21,  23,  12, 17, -23,
            -27,  -2,  -5,  12,  17,   6, 10, -25,
            -26,  -4,  -4, -10,   3,   3, 33, -12,
            -35,  -1, -20, -23, -15,  24, 38, -22,
              0,   0,   0,   0,   0,   0,  0,   0,
        };
        constexpr Table EG_PAWN = {
              0,   0,   0,   0,   0,   0,   0,   0,
            178, 173, 158, 134, 147, 132, 165, 187,
             94, 100,  85,  67,  56,  53,  82,  84,
             32,  24,  13,   5,  -2,   4,  17,  17,
             13,   9,  -3,  -7,  -7,  -8,   3,  -1,
              4,   7,  -6,   1,   0,  -5,  -1,  -8,
             13,   8,   8,  10,  13,   0,   2,  -7,
              0,   0,   0,   0,   0,   0,   0,   0,
        };
        constexpr Table MG_KNIGHT = {
            -167, -89, -34, -49,  61, -97, -15, -107,
             -73, -41,  72,  36,  23,  62,   7,  -17,
             -47,  60,  37,  65,  84, 129,  73,   44,
              -9,  17,  19,  53,  37,  69,  18,   22,
             -13,   4,  16,  13,  28,  19,  21,   -8,
             -23,  -9,  12,  10,  19,  17,  25,  -16,
             -29, -53, -12,  -3,  -1,  18, -14,  -19,
            -105, -21, -58, -33, -17, -28, -19,  -23,
        };
        constexpr Table EG_KNIGHT = {
            -58, -38, -13, -28, -31, -27, -63, -99,
            -25,  -8, -25,  -2,  -9, -25, -24, -52,
            -24, -20,  10,   9,  -1,  -9, -19, -41,
            -17,   3,  22,  22,  22,  11,   8, -18,
            -18,  -6,  16,  25,  16,  17,   4, -18,
            -23,  -3,  -1,  15,  10,  -3, -20, -22,
            -42, -20, -10,  -5,  -2, -20, -23, -44,
            -29, -51, -23, -15, -22, -18, -50, -64,
        };
        constexpr Table MG_BISHOP = {
            -29,   4, -82, -37, -25, -42,   7,  -8,
            -26,  16, -18, -13,  30,  59,  18, -47,
            -16,  37,  43,  40,  35,  50,  37,  -2,
             -4,   5,  19,  50,  37,  37,   7,  -2,
             -6,  13,  13,  26,  34,  12,  10,   4,
              0,  15,  15,  15,  14,  27,  18,  10,
              4,  15,  16,   0,   7,  21,  33,   1,
            -33,  -3, -14, -21, -13, -12, -39, -21,
        };
        constexpr Table EG_BISHOP = {
            -14, -21, -11,  -8,  -7,  -9, -17, -24,
             -8,  -4,   7, -12,  -3, -13,  -4, -14,
              2,  -8,   0,  -1,  -2,   6,   0,   4,
             -3,   9,  12,   9,  14,  10,   3,   2,
             -6,   3,  13,  19,   7,  10,  -3,  -9,
            -12,  -3,   8,  10,  13,   3,  -7, -15,
            -14, -18,  -7,  -1,   4,  -9, -15, -27,
            -23,  -9, -23,  -5,  -9, -16,  -5, -17,
        };
        constexpr Table MG_ROOK = {
             32,  42,  32,  51,  63,   9,  31,  43,
             27,  32,  58,  62,  80,  67,  26,  44,
             -5,  19,  26,  36,  17,  45,  61,  16,
            -24, -11,   7,  26,  24,  35,  -8, -20,
            -36, -26, -12,  -1,   9,  -7,   6, -23,
            -45, -25, -16, -17,   3,   0,  -5, -33,
            -44, -16, -20,  -9,  -1,  11,  -6, -71,
            -19, -13,   1,  17,  16,   7, -37, -26,
        };
        constexpr Table EG_ROOK = {
             13,  10,  18,  15,  12,  12,   8,   5,
             11,  13,  13,  11,  -3,   3,   8,   3,
              7,   7,   7,   5,   4,  -3,  -5,  -3,
              4,   3,  13,   1,   2,   1,  -1,   2,
              3,   5,   8,   4,  -5,  -6,  -8, -11,
             -4,   0,  -5,  -1,  -7, -12,  -8, -16,
             -6,  -6,   0,   2,  -9,  -9, -11,  -3,
             -9,   2,   3,  -1,  -5, -13,   4, -20,
        };
        constexpr Table MG_QUEEN = {
            -28,   0,  29,  12,  59,  44,  43,  45,
            -24, -39,  -5,   1, -16,  57,  28,  54,
            -13, -17,   7,   8,  29,  56,  47,  57,
            -27, -27, -16, -16,  -1,  17,  -2,   1,
             -9, -26,  -9, -10,  -2,  -4,   3,  -3,
            -14,   2, -11,  -2,  -5,   2,  14,   5,
            -35,  -8,  11,   2,   8,  15,  -3,   1,
             -1, -18,  -9,  10, -15, -25, -31, -50,
        };
        constexpr Table EG_QUEEN = {
             -9,  22,  22,  27,  27,  19,  10,  20,
            -17,  20,  32,  41,  58,  25,  30,   0,
            -20,   6,   9,  49,  47,  35,  19,   9,
              3,  22,  24,  45,  57,  40,  57,  36,
            -18,  28,  19,  47,  31,  34,  39,  23,
            -16, -27,  15,   6,   9,  17,  10,   5,
            -22, -23, -30, -16, -16, -23, -36, -32,
            -33, -28, -22, -43,  -5, -32, -20, -41,
        };
        constexpr Table MG_KING = {
            -65,  23,  16, -15, -56, -34,   2,  13,
             29,  -1, -20,  -7,  -8,  -4, -38, -29,
             -9,  24,   2, -16, -20,   6,  22, -22,
            -17, -20, -12, -27, -30, -25, -14, -36,
            -49,  -1, -27, -39, -46, -44, -33, -51,
            -14, -14, -22, -46, -44, -30, -15, -27,
              1,   7,  -8, -64, -43, -16,   9,   8,
            -15,  36,  12, -54,   8, -28,  24,  14,
        };
        constexpr Table EG_KING = {
            -74, -35, -18, -18, -11,  15,   4, -17,
            -12,  17,  14,  17,  17,  38,  23,  11,
             10,  17,  23,  15,  20,  45,  44,  13,
             -8,  22,  24,  27,  26,  33,  26,   3,
            -18,  -4,  21,  24,  27,  23,   9, -11,
            -19,  -3,  11,  21,  23,  16,   7,  -9,
            -27, -11,   4,  13,  14,   4,  -5, -17,
            -53, -34, -21, -11, -28, -14, -24, -43,
        };
        // clang-format on

        constexpr std::array<const Table*, Piece::N_PIECES> MG_TABLES = {&MG_PAWN, &MG_KNIGHT, &MG_BISHOP,
                                                                         &MG_ROOK, &MG_QUEEN,  &MG_KING};
        constexpr std::array<const Table*, Piece::N_PIECES> EG_TABLES = {&EG_PAWN, &EG_KNIGHT, &EG_BISHOP,
                                                                         &EG_ROOK, &EG_QUEEN,  &EG_KING};

        /**
         * @brief Index of a square in the tables : they are written with the 8th rank first, from white's
         * point of view, while square 0 is a1. Black pieces read the tables upside down.
         */
        constexpr int tableIndex(Color color, int square) noexcept
        {
            return color == Color::WHITE ? square ^ 56 : square;
        }
    } // namespace

    namespace
    {
        /**
         * @brief Pieces of a color : bishop pair, rooks on open files, mobility, and attacks on the enemy king's
         * surroundings (returned in kingAttackUnits).
         */
        Score evaluatePieces(const board::State& state, Color us, int& kingAttackUnits) noexcept
        {
            const Color them = us == Color::WHITE ? Color::BLACK : Color::WHITE;
            const uint64_t ourPawns = state.m_piecesBB[us][Piece::PAWN].m_data;
            const uint64_t theirPawns = state.m_piecesBB[them][Piece::PAWN].m_data;
            const board::Bitboard occupancy = state.m_allOccBB;

            // Where pieces can go : not on our pieces, not where an enemy pawn would take them
            const uint64_t mobilityArea = ~state.m_teamsOccBB[us].m_data & ~pawnAttacks(them, theirPawns);

            // The enemy king and the squares around it
            const int theirKing = state.m_kgSquares[them];
            const uint64_t kingZone = board::KING_ATTACKS_MASKS[theirKing].m_data | (1ULL << theirKing);

            Score score;
            kingAttackUnits = 0;
            int kingAttackers = 0;

            if (std::popcount(state.m_piecesBB[us][Piece::BISHOP].m_data) >= 2)
            {
                score += BISHOP_PAIR;
            }

            for (int piece = Piece::KNIGHT; piece <= Piece::QUEEN; piece++)
            {
                for (uint64_t pieces = state.m_piecesBB[us][piece].m_data; pieces != 0; pieces &= pieces - 1)
                {
                    const int square = std::countr_zero(pieces);

                    uint64_t attacks = 0;
                    switch (piece)
                    {
                    case Piece::KNIGHT:
                        attacks = board::KNIGHT_ATTACKS_MASKS[square].m_data;
                        break;
                    case Piece::BISHOP:
                        attacks = board::bishopAttacks(square, occupancy).m_data;
                        break;
                    case Piece::ROOK:
                        attacks = board::rookAttacks(square, occupancy).m_data;
                        break;
                    default:
                        attacks = board::queenAttacks(square, occupancy).m_data;
                        break;
                    }

                    score += MOBILITY[piece] * (std::popcount(attacks & mobilityArea) - MOBILITY_BASE[piece]);

                    if ((attacks & kingZone) != 0)
                    {
                        kingAttackers++;
                        kingAttackUnits += KING_ATTACK_WEIGHT[piece] * std::popcount(attacks & kingZone);
                    }

                    if (piece == Piece::ROOK)
                    {
                        const uint64_t file = fileMask(square & 7);
                        if ((file & ourPawns) == 0)
                        {
                            score += (file & theirPawns) == 0 ? ROOK_OPEN_FILE : ROOK_SEMI_OPEN_FILE;
                        }
                    }
                }
            }

            // A lone attacker is rarely dangerous
            if (kingAttackers < 2)
            {
                kingAttackUnits = 0;
            }

            return score;
        }

        /**
         * @brief Safety of a color's king : its pawn shield, and the attacks of the enemy pieces around it.
         */
        Score evaluateKing(const board::State& state, Color us, int enemyAttackUnits) noexcept
        {
            const int king = state.m_kgSquares[us];
            const int file = king & 7;
            const int rank = us == Color::WHITE ? king >> 3 : 7 - (king >> 3);
            const uint64_t pawns = state.m_piecesBB[us][Piece::PAWN].m_data;
            Score score;

            // Pawn shield, only for a king still on its first two ranks
            if (rank <= 1)
            {
                const uint64_t files = fileMask(file) | adjacentFilesMask(file);
                const uint64_t near =
                    files & (us == Color::WHITE ? 0xFFULL << ((king >> 3) + 1) * 8 : 0xFFULL << ((king >> 3) - 1) * 8);
                const uint64_t far =
                    files & (us == Color::WHITE ? 0xFFULL << ((king >> 3) + 2) * 8 : 0xFFULL << ((king >> 3) - 2) * 8);
                score.mg +=
                    PAWN_SHIELD_NEAR * std::popcount(pawns & near) + PAWN_SHIELD_FAR * std::popcount(pawns & far);
            }

            // Danger grows faster than the attacks : a few coordinated attackers are much worse than one
            score.mg -= std::min(enemyAttackUnits * enemyAttackUnits / 4, KING_DANGER_MAX);

            return score;
        }
    } // namespace

    int evaluate(const board::State& state) noexcept
    {
        std::array<Score, Color::N_COLORS> scores{};
        int phase = 0;

        // Material and piece-square tables
        for (Color color : {Color::WHITE, Color::BLACK})
        {
            for (int piece = Piece::PAWN; piece < Piece::N_PIECES; piece++)
            {
                uint64_t pieces = state.m_piecesBB[color][piece].m_data;

                while (pieces)
                {
                    const int index = tableIndex(color, std::countr_zero(pieces));
                    scores[color] += Score{PIECE_VALUES[piece] + (*MG_TABLES[piece])[index],
                                           EG_VALUE[piece] + (*EG_TABLES[piece])[index]};
                    phase += PHASE_WEIGHT[piece];
                    pieces &= pieces - 1;
                }
            }
        }

        // Pieces and king safety
        std::array<int, Color::N_COLORS> kingAttackUnits{};
        for (Color color : {Color::WHITE, Color::BLACK})
        {
            scores[color] += evaluatePieces(state, color, kingAttackUnits[color]);
        }

        scores[Color::WHITE] += evaluateKing(state, Color::WHITE, kingAttackUnits[Color::BLACK]);
        scores[Color::BLACK] += evaluateKing(state, Color::BLACK, kingAttackUnits[Color::WHITE]);

        // Promotions can bring the phase over its maximum
        const int mgPhase = phase < MAX_PHASE ? phase : MAX_PHASE;
        const int egPhase = MAX_PHASE - mgPhase;

        const int mgScore = scores[Color::WHITE].mg - scores[Color::BLACK].mg;
        const int egScore = scores[Color::WHITE].eg - scores[Color::BLACK].eg;
        const int score = (mgScore * mgPhase + egScore * egPhase) / MAX_PHASE;

        return state.m_sideToMove == Color::WHITE ? score : -score;
    }

} // namespace engine::search
