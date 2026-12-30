/**
 * @file      console_runner.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Handles the game loop in console mode : against the engine, or between two players.
 */

#ifndef CONSOLE_RUNNER_H
#define CONSOLE_RUNNER_H

#include <expected>
#include <memory>
#include <optional>
#include <random>

#include "engine/core/enums.h"
#include "engine/game/game.h"
#include "engine/search/engine_player.h"
#include "engine/search/search.h"

namespace console_runner
{
    /**
     * @class ConsoleRunner
     * @brief Handles the game loop in console mode.
     */
    class ConsoleRunner
    {
      public:
        /**
         * @brief Constructor : instantiate the game
         */
        ConsoleRunner() noexcept;

        /**
         * @brief Constructor using FEN notation string
         *
         * @param [in] fenNotation : the FEN string
         */
        ConsoleRunner(std::string& fenNotation);

        /**
         * @brief Default destructor.
         */
        ~ConsoleRunner() noexcept = default;

        /**
         * @brief Run a game between two players on the same console.
         * Returns when the game is over, or when the input is closed (EOF).
         */
        void runGame() noexcept;

        /**
         * @brief Run a game against the engine. The color and level not given are asked to the player.
         * Returns when the game is over, or when the input is closed (EOF).
         *
         * @param [in] color : the player's color (asked if not set)
         * @param [in] level : the engine's level (asked if not set)
         */
        void runEngineGame(std::optional<engine::core::Color> color,
                           std::optional<engine::search::EngineLevel> level) noexcept;

      private:
        /**
         * @brief The game loop : the engine plays its turns, the player(s) the others.
         */
        void playLoop() noexcept;

        /**
         * @brief Whether the engine plays the side to move.
         */
        bool isEngineToMove() const noexcept;

        /**
         * @brief Let the engine choose and play its move, then render the new state.
         *
         * @return bool : whether a move was played
         */
        bool playEngineMove() noexcept;

        /**
         * @brief If the game is over, print its result.
         *
         * @return bool : whether the game is over
         */
        bool announceResult() const noexcept;

        /**
         * @brief Ask the player's color against the engine (white, black or random).
         *
         * @return std::optional<Color> : the color, or std::nullopt if input is closed (EOF)
         */
        std::optional<engine::core::Color> askColor() noexcept;

        /**
         * @brief Ask the engine's level (easy, medium, hard or max).
         *
         * @return std::optional<EngineLevel> : the level, or std::nullopt if input is closed (EOF)
         */
        std::optional<engine::search::EngineLevel> askLevel() const noexcept;

        /**
         * @brief Ask the user the move he wants to play.
         *
         * @return std::optional<std::string> : the user's input, or std::nullopt if input is closed (EOF)
         */
        std::optional<std::string> askInput() const noexcept;

        /**
         * @brief If previous player called a draw, ask it to the other player.
         *
         * @return std::optional<std::string> : response from other player (yes/no),
         * or std::nullopt if input is closed (EOF)
         */
        std::optional<std::string> askDraw() const noexcept;

        /**
         * @brief Asks user for promotion.
         * Restart until user enters a valid promotion.
         *
         * @return std::optional<Piece> : the requested piece type, or std::nullopt if input is closed (EOF)
         */
        std::optional<engine::core::Piece> askPromotion() const noexcept;

        /**
         * @brief Parses a user input and use it to build a move.
         *
         * @param [in] input : the user input
         * @return std::expected : built move if input is valid or error message if not valid
         */
        std::expected<engine::game::Move, std::string> inputToMove(std::string input) noexcept;

        /**
         * @brief Handles a draw request from a user. Against the engine, the 50-move rule ends the game.
         *
         * @return bool : whether the game ends (draw accepted by both users, or input closed)
         */
        bool handleDrawRequest() noexcept;

        // Game engine instance
        engine::game::Game m_game;

        // The engine, when playing against it
        std::optional<engine::core::Color> m_engineColor;                               // Engine's color
        engine::search::EngineLevel m_engineLevel{engine::search::EngineLevel::MEDIUM}; // Engine's level
        std::unique_ptr<engine::search::Searcher> m_searcher;                           // Engine's search
        std::mt19937 m_random{std::random_device{}()};                                  // Random moves, random color
    };

} // namespace console_runner

#endif // CONSOLE_RUNNER_H