/**
 * @file      engine_player.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief The engine as an online player : its seat, and its levels (from the search module).
 */

#ifndef SERVER_ENGINE_PLAYER_H_
#define SERVER_ENGINE_PLAYER_H_

#include <string>

#include "engine/search/engine_player.h"

namespace server::core
{
    /**
     * @brief Token of the engine's seat in a room (session tokens are 32 hexadecimal characters : no collision).
     */
    inline const std::string ENGINE_TOKEN = "@engine";

    using engine::search::chooseEngineMove;
    using engine::search::EngineLevel;
    using engine::search::engineName;
    using engine::search::parseEngineLevel;
    using engine::search::toString;

} // namespace server::core

#endif // SERVER_ENGINE_PLAYER_H_
