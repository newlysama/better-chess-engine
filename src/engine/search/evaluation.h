/**
 * @file      evaluation.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Static evaluation of a position.
 */

#ifndef EVALUATION_H_
#define EVALUATION_H_

#include "engine/board/state.h"

namespace engine::search
{
    /**
     * @brief Value of each piece in the middle game, in centipawns (used to order captures).
     */
    inline constexpr int PIECE_VALUES[core::Piece::N_PIECES] = {82, 337, 365, 477, 1025, 0};

    /**
     * @brief Evaluate a position, from the side to move's point of view.
     *
     * @details
     * Material and piece-square tables (PeSTO, by Ronald Friederich), with a middle game and an
     * end game value for each piece and square, blended according to the material left on the board
     * (tapered evaluation).
     *
     * @param [in] state : the position
     * @return int : the score in centipawns, positive if the side to move is better
     */
    int evaluate(const board::State& state) noexcept;

} // namespace engine::search

#endif // EVALUATION_H_
