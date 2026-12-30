/**
 * @file      see.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Static exchange evaluation : implementation.
 */

#include "engine/search/see.h"

#include <algorithm>
#include <array>

#include "engine/board/attacks.h"

namespace engine::search
{
    using namespace engine::core;
    using engine::board::Bitboard;

    namespace
    {
        /**
         * @brief Pieces of both sides attacking a square, among the given occupancy (sliders see through the
         * pieces already removed from it : x-rays).
         */
        Bitboard attackersTo(const board::State& state, int square, Bitboard occupancy) noexcept
        {
            const auto& pieces = state.m_piecesBB;

            const Bitboard diagonal =
                pieces[WHITE][BISHOP] | pieces[WHITE][QUEEN] | pieces[BLACK][BISHOP] | pieces[BLACK][QUEEN];
            const Bitboard straight =
                pieces[WHITE][ROOK] | pieces[WHITE][QUEEN] | pieces[BLACK][ROOK] | pieces[BLACK][QUEEN];

            // A white pawn attacks the square if a black pawn on the square would attack the white pawn's one
            const Bitboard attackers =
                (board::PAWN_CAPTURES_MASKS[BLACK][square] & pieces[WHITE][PAWN]) |
                (board::PAWN_CAPTURES_MASKS[WHITE][square] & pieces[BLACK][PAWN]) |
                (board::KNIGHT_ATTACKS_MASKS[square] & (pieces[WHITE][KNIGHT] | pieces[BLACK][KNIGHT])) |
                (board::KING_ATTACKS_MASKS[square] & (pieces[WHITE][KING] | pieces[BLACK][KING])) |
                (board::bishopAttacks(square, occupancy) & diagonal) |
                (board::rookAttacks(square, occupancy) & straight);

            return attackers & occupancy;
        }
    } // namespace

    int see(const board::State& state, const game::Move& move) noexcept
    {
        const MoveType type = move.getMoveType();
        if (type != MoveType::CAPTURE && type != MoveType::EN_PASSANT)
        {
            return 0;
        }

        const int from = move.getFromSquare();
        const int to = move.getToSquare();
        Color side = state.m_sideToMove;

        // Gains of the exchange, from the point of view of the side capturing at each step
        std::array<int, 32> gains{};
        int depth = 0;

        Bitboard occupancy = state.m_allOccBB;
        occupancy.unset(from);

        if (type == MoveType::EN_PASSANT)
        {
            occupancy.unset(side == WHITE ? to - 8 : to + 8);
            gains[0] = SEE_VALUES[PAWN];
        }
        else
        {
            gains[0] = SEE_VALUES[state.m_pieceAt[side == WHITE ? BLACK : WHITE][to]];
        }

        // The piece standing on the square, that the next capture takes
        int onSquare = SEE_VALUES[move.getFromPiece()];

        while (depth + 1 < static_cast<int>(gains.size()))
        {
            side = side == WHITE ? BLACK : WHITE;
            const Bitboard attackers = attackersTo(state, to, occupancy) & state.m_teamsOccBB[side];

            if (attackers.isEmpty())
            {
                break;
            }

            // Least valuable attacker
            Piece attacker = PAWN;
            while ((attackers & state.m_piecesBB[side][attacker]).isEmpty())
            {
                attacker = static_cast<Piece>(attacker + 1);
            }

            // The king can only take last : capturing a defended piece would be illegal
            if (attacker == KING &&
                !(attackersTo(state, to, occupancy) & state.m_teamsOccBB[side == WHITE ? BLACK : WHITE]).isEmpty())
            {
                break;
            }

            depth++;
            gains[depth] = onSquare - gains[depth - 1];
            onSquare = SEE_VALUES[attacker];

            occupancy.unset((attackers & state.m_piecesBB[side][attacker]).lsbIndex());
        }

        // Each side only goes on with the exchange if it gains : back from the last capture
        while (depth > 0)
        {
            gains[depth - 1] = -std::max(-gains[depth - 1], gains[depth]);
            depth--;
        }

        return gains[0];
    }

} // namespace engine::search
