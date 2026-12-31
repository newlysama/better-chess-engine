/**
 * @file      engine_player.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief The engine as a player : implementation.
 */

#include "engine/search/engine_player.h"

#include <algorithm>
#include <format>

namespace engine::search
{
    using namespace std::chrono_literals;

    SearchLimits limitsFor(EngineLevel level) noexcept
    {
        SearchLimits limits;

        switch (level)
        {
        // Depths and nodes, not times : the levels are as strong on a slow server as on a fast one
        case EngineLevel::EASY:
            limits.depth = 1;
            limits.time = 1000ms;
            break;
        case EngineLevel::MEDIUM:
            limits.depth = 3;
            limits.time = 1000ms;
            break;
        case EngineLevel::HARD:
            limits.nodes = 8'000;
            limits.time = 1000ms;
            break;
        case EngineLevel::MAX:
            limits.softTime = 1000ms;
            limits.time = 1500ms;
            break;
        }

        return limits;
    }

    double randomMoveProbability(EngineLevel level) noexcept
    {
        switch (level)
        {
        case EngineLevel::EASY:
            return 0.2;
        case EngineLevel::MEDIUM:
            return 0.06;
        default:
            return 0.0;
        }
    }

    std::optional<engine::game::Move> chooseEngineMove(Searcher& searcher, const engine::game::Game& game,
                                                       EngineLevel level, std::mt19937& random,
                                                       const std::atomic<bool>* stop,
                                                       std::chrono::milliseconds budget) noexcept
    {
        const engine::game::MoveList& moves = game.m_moveList;
        if (moves.size() == 0)
        {
            return std::nullopt;
        }

        // The weaker levels make mistakes : sometimes, any legal move
        std::bernoulli_distribution blunder(randomMoveProbability(level));
        if (blunder(random))
        {
            std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
            return moves.begin()[pick(random)];
        }

        SearchLimits limits = limitsFor(level);
        limits.stop = stop;
        if (budget.count() > 0)
        {
            limits.time = std::min(limits.time, budget);
            limits.softTime = std::min(limits.softTime, budget * 2 / 3);
        }

        return searcher.search(game, limits).bestMove;
    }

    std::chrono::milliseconds thinkingDelay(EngineLevel level, std::size_t legalMoves, std::chrono::milliseconds budget,
                                            std::mt19937& random) noexcept
    {
        if (level == EngineLevel::MAX)
        {
            return 0ms;
        }

        std::uniform_int_distribution<std::chrono::milliseconds::rep> pick(1000, 3000);
        std::chrono::milliseconds delay = legalMoves == 1 ? 300ms : std::chrono::milliseconds{pick(random)};
        return budget.count() > 0 ? std::min(delay, budget) : delay;
    }

    std::optional<EngineLevel> parseEngineLevel(std::string_view text) noexcept
    {
        if (text == "easy")
            return EngineLevel::EASY;
        if (text == "medium")
            return EngineLevel::MEDIUM;
        if (text == "hard")
            return EngineLevel::HARD;
        if (text == "max")
            return EngineLevel::MAX;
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
        case EngineLevel::MAX:
            return "max";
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
        case EngineLevel::MAX:
            return "Engine (Max)";
        }
        return "Engine";
    }

} // namespace engine::search
