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
#include <array>
#include <bit>
#include <climits>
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
        Bound bound = Bound::NONE; // Meaning of the score (low 2 bits) and age of the search (high 6 bits)

        /**
         * @brief Get the meaning of the stored score.
         */
        inline Bound getBound() const noexcept
        {
            return static_cast<Bound>(static_cast<uint8_t>(bound) & BOUND_MASK);
        }

        /**
         * @brief Get the age of the search that stored this position.
         */
        inline uint8_t getAge() const noexcept
        {
            return static_cast<uint8_t>(bound) >> AGE_SHIFT;
        }

        static constexpr uint8_t BOUND_MASK = 0b11;
        static constexpr int AGE_SHIFT = 2;
        static constexpr uint8_t AGE_MASK = 0b111111;
    };

    /**
     * @class TranspositionTable
     * @brief Fixed size hash table of searched positions, indexed by their Zobrist hash.
     *
     * @details
     * Positions are stored in buckets of 4 entries, one cache line each. A new position replaces, in its
     * bucket : the same position (unless it was searched deeper), an empty entry, or else the least useful one,
     * from an older search or searched less deep. Not thread-safe : each searcher owns its table.
     */
    class TranspositionTable
    {
      public:
        /**
         * @brief Constructor : allocates the table.
         *
         * @param [in] sizeMb : size of the table, in MiB (rounded down to a power of 2 buckets)
         */
        explicit TranspositionTable(std::size_t sizeMb)
        {
            std::size_t buckets = (sizeMb * 1024 * 1024) / sizeof(Bucket);
            buckets = buckets < 1 ? 1 : std::bit_floor(buckets);
            m_buckets.resize(buckets);
            m_mask = buckets - 1;
        }

        /**
         * @brief Find a position in the table.
         *
         * @param [in] key : the position's hash
         * @return const TTEntry* : the entry, or nullptr if the position isn't stored
         */
        inline const TTEntry* probe(uint64_t key) const noexcept
        {
            for (const TTEntry& entry : m_buckets[key & m_mask].entries)
            {
                if (entry.key == key && entry.getBound() != Bound::NONE)
                {
                    return &entry;
                }
            }
            return nullptr;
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
            Bucket& bucket = m_buckets[key & m_mask];

            // The same position, or else the least useful entry : empty, then older, then less deep
            TTEntry* replaced = &bucket.entries[0];
            int replacedValue = INT32_MAX;
            for (TTEntry& entry : bucket.entries)
            {
                if (entry.key == key && entry.getBound() != Bound::NONE)
                {
                    replaced = &entry;
                    break;
                }

                const int value = entry.getBound() == Bound::NONE ? INT32_MIN : entry.depth - 8 * this->ageOf(entry);
                if (value < replacedValue)
                {
                    replaced = &entry;
                    replacedValue = value;
                }
            }

            if (replaced->key == key && replaced->getBound() != Bound::NONE)
            {
                // Keep a deeper search of the same position (from this search)
                if (replaced->depth > depth && bound != Bound::EXACT && this->ageOf(*replaced) == 0)
                {
                    return;
                }
                // Keep the known best move if this search didn't find one
                if (move == game::Move{})
                {
                    move = replaced->move;
                }
            }

            const auto packed = static_cast<Bound>(static_cast<uint8_t>(bound) | (m_age << TTEntry::AGE_SHIFT));
            *replaced = TTEntry{key, move, static_cast<int16_t>(score), static_cast<int8_t>(depth), packed};
        }

        /**
         * @brief Start a new search : the entries stored so far become older.
         */
        inline void newSearch() noexcept
        {
            m_age = (m_age + 1) & TTEntry::AGE_MASK;
        }

        /**
         * @brief Empty the table (new game).
         */
        inline void clear() noexcept
        {
            std::fill(m_buckets.begin(), m_buckets.end(), Bucket{});
            m_age = 0;
        }

        /**
         * @brief Get the number of entries of the table.
         */
        inline std::size_t size() const noexcept
        {
            return m_buckets.size() * BUCKET_SIZE;
        }

      private:
        static constexpr std::size_t BUCKET_SIZE = 4;

        /**
         * @struct Bucket
         * @brief The entries sharing a slot, on one cache line.
         */
        struct alignas(64) Bucket
        {
            std::array<TTEntry, BUCKET_SIZE> entries{};
        };

        /**
         * @brief Number of searches since an entry was stored (0 : the current search).
         */
        inline int ageOf(const TTEntry& entry) const noexcept
        {
            return (m_age - entry.getAge()) & TTEntry::AGE_MASK;
        }

        std::vector<Bucket> m_buckets; // Buckets of entries
        std::size_t m_mask = 0;        // Mask giving the bucket of a hash
        uint8_t m_age = 0;             // Age of the current search
    };
} // namespace engine::search

#endif // TRANSPOSITION_TABLE_H_
