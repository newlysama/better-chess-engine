/**
 * @file      attacks.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Squares attacked by sliding pieces, for a given occupancy (magic bitboards).
 */

#ifndef ATTACKS_H_
#define ATTACKS_H_

#include "engine/board/bitboard.h"
#include "engine/board/magic_const.h"
#include "engine/board/mask.h"

namespace engine::board
{
    /**
     * @brief Squares a rook attacks from a square, given the occupancy (the first piece met in each direction
     * is attacked, and blocks the ray).
     */
    inline Bitboard rookAttacks(int square, Bitboard occupancy) noexcept
    {
        const Bitboard relevant = occupancy & ROOK_RELEVANT_MASKS[square];
        const uint64_t index = (relevant.m_data * rookMagics[square].m_data) >> rookShifts[square];
        return ROOK_ATTACKS_TABLE[square][index];
    }

    /**
     * @brief Squares a bishop attacks from a square, given the occupancy.
     */
    inline Bitboard bishopAttacks(int square, Bitboard occupancy) noexcept
    {
        const Bitboard relevant = occupancy & BISHOP_RELEVANT_MASKS[square];
        const uint64_t index = (relevant.m_data * bishopMagics[square].m_data) >> bishopShifts[square];
        return BISHOP_ATTACKS_TABLE[square][index];
    }

    /**
     * @brief Squares a queen attacks from a square, given the occupancy.
     */
    inline Bitboard queenAttacks(int square, Bitboard occupancy) noexcept
    {
        return rookAttacks(square, occupancy) | bishopAttacks(square, occupancy);
    }

} // namespace engine::board

#endif // ATTACKS_H_
