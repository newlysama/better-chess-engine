/**
 * @file      search_stack.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Stack of previous states, used to make and unmake moves while exploring positions.
 */

#ifndef SEARCH_STACK_H_
#define SEARCH_STACK_H_

#include <cassert>
#include <vector>

#include "engine/game/game.h"

namespace engine::game
{
    /**
     * @class SearchStack
     * @brief Saves the previous states of a game while exploring positions (perft, search).
     *
     * @details
     * Each made move saves the previous state and legal moves list, so it can be unmade efficiently.
     * The stack is MAX_PLY deep, relatively to the root position of the exploration : it must never
     * be used to store a whole game (use Game::playMove() for that).
     * Each exploration thread needs its own SearchStack. Its storage is allocated on the heap,
     * so it can safely be declared on any thread's stack.
     */
    class SearchStack
    {
      public:
        static constexpr std::size_t MAX_PLY = 256; // Maximum exploration depth

        /**
         * @brief Constructor : allocates the stack.
         */
        SearchStack()
            : m_unmakeStack(MAX_PLY)
            , m_moveListStack(MAX_PLY)
        {
        }

        /**
         * @brief Default destructor.
         */
        ~SearchStack() noexcept = default;

        /**
         * @brief Make a move in a game, saving its previous state and legal moves list.
         *
         * @param [in, out] game : the game to make the move in
         * @param [in]      move : the move to make
         */
        inline void makeMove(Game& game, const Move& move) noexcept
        {
            assert(m_size < MAX_PLY && "SearchStack overflow: exploration is deeper than MAX_PLY");

            m_moveListStack[m_size] = game.m_moveList;
            game.makeMove(move, m_unmakeStack[m_size]);

            m_size++;
        }

        /**
         * @brief Unmake the last move made in a game, restoring its previous state and legal moves list.
         *
         * @param [in, out] game : the game to unmake the move in
         * @param [in]      move : the move to unmake (the last made one)
         */
        inline void unmakeMove(Game& game, const Move& move) noexcept
        {
            assert(m_size > 0 && "SearchStack underflow: no move to unmake");

            m_size--;

            game.unmakeMove(move, m_unmakeStack[m_size]);
            game.m_moveList = m_moveListStack[m_size];
        }

        /**
         * @brief Make a null move in a game (the side to move passes), saving its previous state and legal moves list.
         *
         * @param [in, out] game : the game to make the null move in (its side to move must not be in check)
         */
        inline void makeNullMove(Game& game) noexcept
        {
            assert(m_size < MAX_PLY && "SearchStack overflow: exploration is deeper than MAX_PLY");

            m_moveListStack[m_size] = game.m_moveList;
            game.makeNullMove(m_unmakeStack[m_size]);

            m_size++;
        }

        /**
         * @brief Unmake the last null move made in a game, restoring its previous state and legal moves list.
         *
         * @param [in, out] game : the game to unmake the null move in
         */
        inline void unmakeNullMove(Game& game) noexcept
        {
            assert(m_size > 0 && "SearchStack underflow: no move to unmake");

            m_size--;

            game.unmakeNullMove(m_unmakeStack[m_size]);
            game.m_moveList = m_moveListStack[m_size];
        }

        /**
         * @brief Get the number of moves currently made.
         *
         * @return std::size_t : the stack's size
         */
        inline std::size_t size() const noexcept
        {
            return m_size;
        }

        /**
         * @brief Forget every saved state (the made moves can't be unmade anymore).
         */
        inline void clear() noexcept
        {
            m_size = 0;
        }

      private:
        std::vector<UnmakeInfo> m_unmakeStack; // Previous states, to unmake moves efficiently
        std::vector<MoveList> m_moveListStack; // Previous legal moves lists
        std::size_t m_size = 0;                // Number of moves currently made
    };
} // namespace engine::game

#endif // SEARCH_STACK_H_
