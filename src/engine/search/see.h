/**
 * @file      see.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Static exchange evaluation : the material won or lost by a capture, once every exchange on its square
 * is played out.
 */

#ifndef SEE_H_
#define SEE_H_

#include "engine/board/state.h"
#include "engine/game/move.h"

namespace engine::search
{
    /**
     * @brief Values of the pieces for the exchanges (the king can't be captured : it only recaptures last).
     */
    inline constexpr int SEE_VALUES[core::Piece::N_PIECES] = {100, 320, 330, 500, 900, 20000};

    /**
     * @brief Evaluate a capture statically : both sides capture on its square with their least valuable
     * attacker (x-rays included), and each one can stop when going on would lose material.
     *
     * @param [in] state : the position, before the move
     * @param [in] move  : the move (0 if it captures nothing)
     * @return int : the material won (positive) or lost (negative) by the side to move, in SEE_VALUES
     */
    int see(const board::State& state, const game::Move& move) noexcept;

} // namespace engine::search

#endif // SEE_H_
