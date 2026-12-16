/**
 * @file      engine_player.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief The engine as a player : implementation.
 */

#include "server/core/engine_player.h"

#include <format>

namespace server::core
{
    using namespace std::chrono_literals;

    engine::search::SearchLimits limitsFor(EngineLevel level) noexcept
    {
        engine::search::SearchLimits limits;

        switch (level)
        {
        case EngineLevel::EASY:
            limits.depth = 2;
            limits.time = 200ms;
            break;
        case EngineLevel::MEDIUM:
            limits.time = 500ms;
            break;
        case EngineLevel::HARD:
            limits.time = 1500ms;
            break;
        }

        return limits;
    }

    double randomMoveProbability(EngineLevel level) noexcept
    {
        return level == EngineLevel::EASY ? 0.2 : 0.0;
    }

    std::optional<engine::game::Move> chooseEngineMove(engine::search::Searcher& searcher,
                                                       const engine::game::Game& game, EngineLevel level,
                                                       std::mt19937& random, const std::atomic<bool>* stop) noexcept
    {
        const engine::game::MoveList& moves = game.m_moveList;
        if (moves.size() == 0)
        {
            return std::nullopt;
        }

        // The easy level makes mistakes : sometimes, any legal move
        std::bernoulli_distribution blunder(randomMoveProbability(level));
        if (blunder(random))
        {
            std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
            return moves.begin()[pick(random)];
        }

        engine::search::SearchLimits limits = limitsFor(level);
        limits.stop = stop;

        return searcher.search(game, limits).bestMove;
    }

    std::optional<EngineLevel> parseEngineLevel(std::string_view text) noexcept
    {
        if (text == "easy")
            return EngineLevel::EASY;
        if (text == "medium")
            return EngineLevel::MEDIUM;
        if (text == "hard")
            return EngineLevel::HARD;
        return std::nullopt;
    }

    std::string_view toString(EngineLevel level) noexcept
    {
        switch (level)
        {
        case EngineLevel::EASY:
            return "easy";
        case EngineLevel::MEDIUM:
            return "medium";
        case EngineLevel::HARD:
            return "hard";
        }
        return "unknown";
    }

    std::string engineName(EngineLevel level)
    {
        switch (level)
        {
        case EngineLevel::EASY:
            return "Engine (Easy)";
        case EngineLevel::MEDIUM:
            return "Engine (Medium)";
        case EngineLevel::HARD:
            return "Engine (Hard)";
        }
        return "Engine";
    }

} // namespace server::core
