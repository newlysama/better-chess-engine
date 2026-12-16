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

#include <optional>
#include <random>
#include <string>
#include <string_view>

#include "engine/game/game.h"
#include "engine/search/search.h"

namespace server::core
{
    /**
     * @brief Token of the engine's seat in a room (session tokens are 32 hexadecimal characters : no collision).
     */
    inline const std::string ENGINE_TOKEN = "@engine";

    /**
     * @enum EngineLevel
     * @brief Difficulty levels of the engine.
     */
    enum class EngineLevel
    {
        EASY = 0,   // Shallow search, and sometimes a random move
        MEDIUM = 1, // 0.5 s per move
        HARD = 2,   // 1.5 s per move
    };

    /**
     * @brief Search limits of a level.
     */
    engine::search::SearchLimits limitsFor(EngineLevel level) noexcept;

    /**
     * @brief Probability that the engine plays a random legal move instead of searching (EASY only).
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
     * @return the move, or nothing if the game is over
     */
    std::optional<engine::game::Move> chooseEngineMove(engine::search::Searcher& searcher,
                                                       const engine::game::Game& game, EngineLevel level,
                                                       std::mt19937& random,
                                                       const std::atomic<bool>* stop = nullptr) noexcept;

    /**
     * @brief Parse a level ("easy", "medium", "hard").
     */
    std::optional<EngineLevel> parseEngineLevel(std::string_view text) noexcept;

    /**
     * @brief Get the protocol name of a level ("easy", "medium", "hard").
     */
    std::string_view toString(EngineLevel level) noexcept;

    /**
     * @brief Get the displayed name of the engine at a level (e.g. "Engine (Medium)").
     */
    std::string engineName(EngineLevel level);

} // namespace server::core

#endif // ENGINE_PLAYER_H_
