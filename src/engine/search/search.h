/**
 * @file      search.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Search of the best move of a position.
 */

#ifndef SEARCH_H_
#define SEARCH_H_

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "engine/game/game.h"
#include "engine/game/search_stack.h"
#include "engine/search/transposition_table.h"

namespace engine::search
{
    inline constexpr int MAX_DEPTH = 64; // Maximum search depth
    inline constexpr int INF = 32000;    // Bigger than any score
    inline constexpr int MATE = 31000;   // Score of a checkmate on the board (minus its distance in plies)
    inline constexpr int MATE_BOUND = MATE - static_cast<int>(game::SearchStack::MAX_PLY); // Below : not a mate
    inline constexpr int DRAW = 0;                                                         // Score of a draw

    /**
     * @brief Whether a score announces a checkmate (for either side).
     */
    inline constexpr bool isMateScore(int score) noexcept
    {
        return score >= MATE_BOUND || score <= -MATE_BOUND;
    }

    /**
     * @struct SearchLimits
     * @brief When to stop searching. The search stops at the first limit reached.
     */
    struct SearchLimits
    {
        int depth = MAX_DEPTH;                   // Maximum depth, in plies
        std::chrono::milliseconds time{0};       // Maximum time (0 : no limit)
        std::chrono::milliseconds softTime{0};   // Target time : no new depth past it, scaled by the best move's
                                                 // stability (0 : half of time)
        uint64_t nodes = 0;                      // Maximum number of nodes (0 : no limit)
        const std::atomic<bool>* stop = nullptr; // Stops the search once set (optional, owned by the caller)
    };

    /**
     * @struct SearchResult
     * @brief Result of a search (or of its last completed depth).
     */
    struct SearchResult
    {
        std::optional<game::Move> bestMove;   // Best move (none if the game is over)
        int score = 0;                        // Score, from the side to move's point of view
        int depth = 0;                        // Last completed depth
        uint64_t nodes = 0;                   // Number of positions searched
        std::chrono::milliseconds elapsed{0}; // Time spent
        std::vector<game::Move> pv;           // Principal variation : the expected best line
    };

    /**
     * @class Searcher
     * @brief Searches the best move of a position.
     *
     * @details
     * Negamax with alpha-beta pruning (principal variation search), iterative deepening with aspiration
     * windows, quiescence search with delta pruning, check extension, transposition table.
     * Selectivity : reverse futility, futility and null move pruning, late move reductions.
     * Move ordering : transposition table move, captures by MVV-LVA (those losing material, by static exchange
     * evaluation, last), killer moves, history heuristic.
     * Draws by repetition (including the game's history), 50-move rule and insufficient material are detected.
     *
     * A searcher owns its search stack and transposition table : use one per thread.
     * stop() can be called from another thread to end the search early.
     */
    class Searcher
    {
      public:
        using InfoCallback = std::function<void(const SearchResult&)>;

        /**
         * @brief Constructor.
         *
         * @param [in] ttSizeMb : size of the transposition table, in MiB
         */
        explicit Searcher(std::size_t ttSizeMb = 16);

        /**
         * @brief Search the best move of a game's current position.
         * Always returns a legal move if there is one, even if the limits are reached very early.
         *
         * @param [in] game   : the game (copied : the search doesn't change it)
         * @param [in] limits : when to stop
         * @param [in] onInfo : called after each completed depth (optional)
         * @return SearchResult : the result of the last completed depth
         */
        SearchResult search(const game::Game& game, const SearchLimits& limits, const InfoCallback& onInfo = {});

        /**
         * @brief Ask the running search to stop as soon as possible (thread-safe).
         */
        inline void stop() noexcept
        {
            m_stopRequested.store(true, std::memory_order_relaxed);
        }

        /**
         * @brief Forget everything learnt from the previous searches (new game).
         */
        void clear() noexcept;

      private:
        static constexpr std::size_t MAX_PLY = game::SearchStack::MAX_PLY;

        /**
         * @brief Alpha-beta search of the current position.
         *
         * @param [in] depth     : remaining depth
         * @param [in] ply       : distance to the root
         * @param [in] alpha     : lower bound of the window
         * @param [in] beta      : upper bound of the window
         * @param [in] allowNull : whether a null move can be tried (not right after another one)
         * @return int : the score, from the side to move's point of view
         */
        int negamax(int depth, int ply, int alpha, int beta, bool allowNull = true);

        /**
         * @brief Search captures only, until the position is quiet (avoids the horizon effect).
         */
        int quiescence(int ply, int alpha, int beta);

        /**
         * @brief The static evaluation of the current position, from a cache of the evaluated positions : the
         * same position is often evaluated again (by another move order, the next depth...).
         *
         * @return int : the evaluation, from the side to move's point of view
         */
        int staticEval() noexcept;

        /**
         * @brief Whether the current position is a draw by repetition, 50-move rule or insufficient material.
         */
        bool isDraw() const noexcept;

        /**
         * @brief Make a move and record the new position's hash (its legal moves are generated by its search).
         */
        void makeMove(const game::Move& move);

        /**
         * @brief Unmake the last made move.
         */
        void unmakeMove(const game::Move& move);

        /**
         * @brief Make a null move (the side to move passes) and record the new position's hash.
         */
        void makeNullMove();

        /**
         * @brief Unmake the last made null move.
         */
        void unmakeNullMove();

        /**
         * @brief Give each legal move of the current position an ordering score (higher : searched first).
         */
        void scoreMoves(const game::Move& ttMove, int ply, std::array<int, 256>& scores) const noexcept;

        /**
         * @brief Get the legal moves of the current position : one list per ply of the searched line, so that
         * searching a move doesn't overwrite its parent's list (no copy).
         */
        inline game::MoveList& moves() noexcept
        {
            return m_moveLists[m_made];
        }

        inline const game::MoveList& moves() const noexcept
        {
            return m_moveLists[m_made];
        }

        /**
         * @brief Whether the search must stop (limits reached, or stop() called).
         */
        bool shouldStop() noexcept;

        game::Game m_game;                       // Searched position
        std::vector<game::UnmakeInfo> m_unmake;  // Previous states of the searched line
        std::vector<game::MoveList> m_moveLists; // Legal moves of each position of the searched line
        std::size_t m_made = 0;                  // Number of moves made in the searched line
        TranspositionTable m_tt;                 // Positions already searched
        std::vector<uint64_t> m_evalCache;       // Evaluated positions : the hash's high bits, the evaluation
        std::vector<uint64_t> m_hashes; // Hash of every position since the game's start (game, then searched line)

        std::array<std::array<game::Move, 2>, MAX_PLY> m_killers{}; // Quiet moves causing cutoffs
        std::array<std::array<std::array<int, 64>, 64>, core::Color::N_COLORS> m_history{}; // Quiet moves scores
        std::vector<std::array<game::Move, MAX_PLY>> m_pv;                                  // Principal variations
        std::array<int, MAX_PLY> m_pvLength{};                                              // Their lengths

        SearchLimits m_limits;                         // Current limits
        std::chrono::steady_clock::time_point m_start; // Search's start
        uint64_t m_nodes = 0;                          // Searched nodes
        bool m_stopped = false;                        // The search was interrupted
        bool m_canStop = false;                        // False until a first depth is completed
        std::atomic<bool> m_stopRequested = false;     // stop() was called
    };

} // namespace engine::search

#endif // SEARCH_H_
