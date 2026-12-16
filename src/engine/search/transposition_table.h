/**
 * @file      transposition_table.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Transposition table : cache of the positions already searched.
 */

#ifndef TRANSPOSITION_TABLE_H_
#define TRANSPOSITION_TABLE_H_

#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>

#include "engine/game/move.h"

namespace engine::search
{
    /**
     * @enum Bound
     * @brief What a stored score means, relatively to the search window it was found with.
     */
    enum class Bound : uint8_t
    {
        NONE = 0,  // Empty entry
        EXACT = 1, // The exact score
        LOWER = 2, // At least this score (the search failed high)
        UPPER = 3  // At most this score (the search failed low)
    };

    /**
     * @struct TTEntry
     * @brief A searched position (16 bytes).
     */
    struct TTEntry
    {
        uint64_t key = 0ULL;       // Position's hash
        game::Move move{};         // Best move found (or none)
        int16_t score = 0;         // Score, mate scores relative to this position
        int8_t depth = 0;          // Depth of the search
        Bound bound = Bound::NONE; // Meaning of the score
    };

    /**
     * @class TranspositionTable
     * @brief Fixed size hash table of searched positions, indexed by their Zobrist hash.
     *
     * @details
     * One entry per slot : a new position replaces the stored one, unless it is the same position
     * searched less deep. Not thread-safe : each searcher owns its table.
     */
    class TranspositionTable
    {
      public:
        /**
         * @brief Constructor : allocates the table.
         *
         * @param [in] sizeMb : size of the table, in MiB (rounded down to a power of 2 entries)
         */
        explicit TranspositionTable(std::size_t sizeMb)
        {
            std::size_t entries = (sizeMb * 1024 * 1024) / sizeof(TTEntry);
            entries = entries < 1 ? 1 : std::bit_floor(entries);
            m_entries.resize(entries);
            m_mask = entries - 1;
        }

        /**
         * @brief Find a position in the table.
         *
         * @param [in] key : the position's hash
         * @return const TTEntry* : the entry, or nullptr if the position isn't stored
         */
        inline const TTEntry* probe(uint64_t key) const noexcept
        {
            const TTEntry& entry = m_entries[key & m_mask];
            return entry.bound != Bound::NONE && entry.key == key ? &entry : nullptr;
        }

        /**
         * @brief Store a searched position.
         *
         * @param [in] key   : the position's hash
         * @param [in] move  : the best move found (or none)
         * @param [in] score : the score, mate scores relative to this position
         * @param [in] depth : the search depth
         * @param [in] bound : the meaning of the score
         */
        inline void store(uint64_t key, game::Move move, int score, int depth, Bound bound) noexcept
        {
            TTEntry& entry = m_entries[key & m_mask];

            // Keep a deeper search of the same position
            if (entry.key == key && entry.depth > depth && bound != Bound::EXACT)
            {
                return;
            }

            // Keep the known best move if this search didn't find one
            if (move == game::Move{} && entry.key == key)
            {
                move = entry.move;
            }

            entry = TTEntry{key, move, static_cast<int16_t>(score), static_cast<int8_t>(depth), bound};
        }

        /**
         * @brief Empty the table (new game).
         */
        inline void clear() noexcept
        {
            std::fill(m_entries.begin(), m_entries.end(), TTEntry{});
        }

        /**
         * @brief Get the number of entries of the table.
         */
        inline std::size_t size() const noexcept
        {
            return m_entries.size();
        }

      private:
        std::vector<TTEntry> m_entries; // Entries
        std::size_t m_mask = 0;         // Mask giving the slot of a hash
    };

} // namespace engine::search

#endif // TRANSPOSITION_TABLE_H_
