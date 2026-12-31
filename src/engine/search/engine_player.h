/**
 * @file      engine_player.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief The engine as a player : difficulty levels, and how it chooses its moves.
 */

#ifndef ENGINE_PLAYER_H_
#define ENGINE_PLAYER_H_

#include <chrono>
#include <optional>
#include <random>
#include <string>
#include <string_view>

#include "engine/game/game.h"
#include "engine/search/search.h"

namespace engine::search
{
    /**
     * @enum EngineLevel
     * @brief Difficulty levels of the engine.
     */
    enum class EngineLevel
    {
        EASY = 0,   // A beginner (about 1000 Elo) : a 1-ply search, and a random move 20 % of the time
        MEDIUM = 1, // A casual player (about 1500 Elo) : a 3-ply search, and a random move 6 % of the time
        HARD = 2,   // A club player (about 2000 Elo) : 8,000 nodes per move
        MAX = 3,    // Full strength : 1.5 s per move
    };

    /**
     * @brief Search limits of a level.
     */
    SearchLimits limitsFor(EngineLevel level) noexcept;

    /**
     * @brief Probability that the engine plays a random legal move instead of searching (EASY and MEDIUM).
     */
    double randomMoveProbability(EngineLevel level) noexcept;

    /**
     * @brief Choose the engine's move in a game.
     *
     * @param [in, out] searcher : the searcher to use (owned by the calling thread)
     * @param [in]      game     : the game, whose side to move is the engine
     * @param [in]      level    : the engine's level
     * @param [in, out] random   : random generator (random moves of the easy level)
     * @param [in]      stop     : stops the search once set (optional)
     * @param [in]      budget   : most time the search may take, on a clock (0 : the level's own limits)
     * @return the move, or nothing if the game is over
     */
    std::optional<engine::game::Move> chooseEngineMove(Searcher& searcher, const engine::game::Game& game,
                                                       EngineLevel level, std::mt19937& random,
                                                       const std::atomic<bool>* stop = nullptr,
                                                       std::chrono::milliseconds budget = {}) noexcept;

    /**
     * @brief Time the weaker levels wait before playing, as a human would : 1 to 3 s, 0.3 s for a forced
     * move, none for MAX (full strength plays as fast as it can).
     *
     * @param [in]      level      : the engine's level
     * @param [in]      legalMoves : number of legal moves
     * @param [in]      budget     : most time the move may take, on a clock (0 : no clock)
     * @param [in, out] random     : random generator
     * @return the time to wait, search included, at most the budget
     */
    std::chrono::milliseconds thinkingDelay(EngineLevel level, std::size_t legalMoves, std::chrono::milliseconds budget,
                                            std::mt19937& random) noexcept;

    /**
     * @brief Parse a level ("easy", "medium", "hard", "max").
     */
    std::optional<EngineLevel> parseEngineLevel(std::string_view text) noexcept;

    /**
     * @brief Get the protocol name of a level ("easy", "medium", "hard", "max").
     */
    std::string_view toString(EngineLevel level) noexcept;

    /**
     * @brief Get the displayed name of the engine at a level (e.g. "Engine (Medium)").
     */
    std::string engineName(EngineLevel level);

} // namespace engine::search

#endif // ENGINE_PLAYER_H_
