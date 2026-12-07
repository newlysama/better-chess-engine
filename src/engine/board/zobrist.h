/**
 * @file      zobrist.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Zobrist keys, used to hash positions (repetition detection).
 */

#ifndef ZOBRIST_H_
#define ZOBRIST_H_

#include <array>
#include <cstdint>

#include "engine/core/enums.h"

namespace engine::board::zobrist
{
    /**
     * @struct Keys
     * @brief Holds every random key needed to hash a position.
     *
     * @details
     * A position's hash is the XOR of :
     * - one key per (color, piece, square) present on the board
     * - the side key if Black is to move
     * - the key of the current castling rights combination (16 possible)
     * - the key of the en passant file, if an en passant capture is actually possible
     */
    struct Keys
    {
        std::array<std::array<std::array<uint64_t, 64>, core::Piece::N_PIECES>, core::Color::N_COLORS> pieces{};
        uint64_t side = 0;
        std::array<uint64_t, 16> castling{};
        std::array<uint64_t, core::File::N_FILES> epFile{};
    };

    /**
     * @brief SplitMix64 pseudo random generator step (compile-time friendly).
     *
     * @param [in, out] seed : generator state, updated at each call
     * @return uint64_t : the generated number
     */
    inline constexpr uint64_t splitMix64(uint64_t& seed) noexcept
    {
        seed += 0x9E37'79B9'7F4A'7C15ULL;

        uint64_t z = seed;
        z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBULL;

        return z ^ (z >> 31);
    }

    /**
     * @brief Generates every Zobrist key from a fixed seed.
     *
     * @return Keys : the generated keys
     */
    inline constexpr Keys generateKeys() noexcept
    {
        Keys keys;
        uint64_t seed = 0x2025'BCE0'C0FF'EEULL;

        for (auto& color : keys.pieces)
        {
            for (auto& piece : color)
            {
                for (uint64_t& square : piece)
                {
                    square = splitMix64(seed);
                }
            }
        }

        keys.side = splitMix64(seed);

        for (uint64_t& castling : keys.castling)
        {
            castling = splitMix64(seed);
        }

        for (uint64_t& file : keys.epFile)
        {
            file = splitMix64(seed);
        }

        return keys;
    }

    /**
     * @brief Zobrist keys, computed at compile time.
     */
    inline constexpr Keys KEYS = generateKeys();

} // namespace engine::board::zobrist

#endif // ZOBRIST_H_
