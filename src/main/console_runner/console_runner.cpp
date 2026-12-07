/**
 * @file      console_runner.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Implementation of the game loop in console mode.
 */

#include "main/console_runner/console_runner.h"

#include <iostream>
#include <print>

#include "engine/core/const.h"
#include "logging/logging.h"
#include "ui/console/console_ui.h"
#include "utils/enums_to_string.h"
#include "utils/utils.h"

namespace console_runner
{
    using namespace ui::console;
    using namespace engine::core;
    using namespace engine::game;

    ConsoleRunner::ConsoleRunner() noexcept
        : m_game(Game{})
    {
    }

    ConsoleRunner::ConsoleRunner(std::string& fenNotation)
        : m_game(Game{fenNotation})
    {
    }

    std::optional<std::string> ConsoleRunner::askInput() const noexcept
    {
        std::string input;

        if (m_game.m_state.m_halfMoveClock >= 100)
        {
            std::print("Move to play (ex: \"A2B3\") | Undo last move (\"U\") | Draw (\"draw\"): ");
        }
        else
        {
            std::print("Move to play (ex: \"A2B3\") | Undo last move (\"U\"): ");
        }

        if (!(std::cin >> input))
        {
            LOG_INFO("Console input closed");
            return std::nullopt;
        }

        LOG_INFO("Got user console input: {}", input);

        return input;
    }

    std::optional<std::string> ConsoleRunner::askDraw() const noexcept
    {
        std::string input;
        std::print("{} player asked for a draw, accept ? (yes/no): ", utils::toString(m_game.m_state.m_sideToMove));

        while (true)
        {
            if (!(std::cin >> input))
            {
                LOG_INFO("Console input closed");
                return std::nullopt;
            }

            if (input == "yes" || input == "no")
            {
                LOG_INFO("Draw response from enemy player: {}", input);
                return input;
            }
            else
            {
                std::print("Invalid response: [{}], please enter yes/no : ", input);
            }
        }
    }

    std::optional<Piece> ConsoleRunner::askPromotion() const noexcept
    {
        std::string promotion;
        Piece piece;

        std::print("Select a promotion type (lowercase piece name): ");

        while (true)
        {
            if (!(std::cin >> promotion))
            {
                LOG_INFO("Console input closed");
                return std::nullopt;
            }

            piece = utils::fromString(promotion);

            if (piece == Piece::UNKNOWN_PIECE || piece == Piece::KING || piece == Piece::PAWN)
            {
                LOG_INFO("User entered non existing piece: {}", promotion);
                std::print("Please enter a valid piece (queen, rook, bishop or knight): ");
            }
            else
            {
                break;
            }
        }

        return piece;
    }

    std::expected<Move, std::string> ConsoleRunner::inputToMove(std::string input) noexcept
    {
        if (input.size() != 4)
        {
            return std::unexpected(std::format("Invalid input size: {}", input.size()));
        }

        std::string fromStr = input.substr(0, 2);
        std::string toStr = input.substr(2, 2);

        int fromSquare;
        int toSquare;

        // Check if from square input is valid
        if (SQUARE_INDEX.find(fromStr) != SQUARE_INDEX.end())
        {
            fromSquare = SQUARE_INDEX.at(fromStr);
        }
        else
        {
            return std::unexpected(std::format("Entered an initial square does not exist: {}", fromStr));
        }

        // Check if destination square input is valid
        if (SQUARE_INDEX.find(toStr) != SQUARE_INDEX.end())
        {
            toSquare = SQUARE_INDEX.at(toStr);
        }
        else
        {
            return std::unexpected(std::format("Entered a destination square does not exist: {}", toStr));
        }

        // If the requested move exists, return it.
        for (std::size_t i = 0; i < m_game.m_moveList.size(); i++)
        {
            Move current = m_game.m_moveList[i];

            if (current.getFromSquare() == fromSquare && current.getToSquare() == toSquare)
            {
                return current;
            }
        }

        return std::unexpected(std::format("Entered move is not legal: {} --> {}", fromStr, toStr));
    }

    bool ConsoleRunner::handleDrawRequest() noexcept
    {
        LOG_INFO("Player {} is calling a draw", utils::toString(m_game.m_state.m_sideToMove));

        if (m_game.m_state.m_halfMoveClock >= 100)
        {
            while (true)
            {
                // Ask the enemy player his response to the draw request
                std::optional<std::string> drawResponse = this->askDraw();

                if (!drawResponse)
                {
                    std::println("\nInput closed, leaving the game.");
                    return true;
                }

                if (drawResponse.value() == "yes")
                {
                    LOG_INFO("Both players acctepted the draw. Ending the this->");
                    std::println("Game ended on a draw");

                    return true;
                }
                else
                {
                    LOG_INFO("Enemy player refused the draw request, continuing");
                    std::println("Enemy player refused the draw request, continuing");

                    return false;
                }
            }
        }
        else
        {
            LOG_INFO("Draw request is not valid, current Half Move Clock is {}", m_game.m_state.m_halfMoveClock);
            std::println("Cannot draw until Half Move Clock reaches 100.");

            return false;
        }
    }

    void ConsoleRunner::runGame() noexcept
    {
        // Load UI header
        ConsoleUI::loadHeader();

        // Print initial state
        ConsoleUI::RenderState(m_game.m_state);
        bool canUndo = false;

        while (true)
        {
            std::optional<std::string> input = this->askInput();

            if (!input)
            {
                std::println("\nInput closed, leaving the game.");
                return;
            }

            const std::string& userInput = input.value();

            if (userInput == "U" || userInput == "u")
            {
                if (canUndo == false)
                {
                    std::println("Cannot undo more than 1 move OR if no move have been played");
                    continue;
                }
                else
                {
                    m_game.undoMove();
                    canUndo = false;

                    ConsoleUI::RenderState(m_game.m_state);
                    std::println("Last move have been reversed");

                    continue;
                }
            }

            if (userInput == "draw")
            {
                bool isDraw = this->handleDrawRequest();

                if (isDraw)
                {
                    return;
                }
                else
                {
                    continue;
                }
            }

            auto move = this->inputToMove(userInput);

            if (!move)
            {
                LOG_DEBUG(move.error());
                std::println("{}", move.error());
                continue;
            }

            if (move.value().isPromotion() == true)
            {
                std::optional<Piece> promotion = this->askPromotion();

                if (!promotion)
                {
                    std::println("\nInput closed, leaving the game.");
                    return;
                }

                move.value().setPromotionPiece(promotion.value());
            }

            auto played = m_game.playMove(move.value());

            if (!played)
            {
                LOG_ERROR(played.error());
                std::println("{}", played.error());
                continue;
            }

            canUndo = true;

            // Print new state
            ConsoleUI::RenderState(m_game.m_state);

            GameStatus status = m_game.getStatus();

            if (status == GameStatus::CHECKMATE)
            {
                // The side to move is the one that got checkmated
                Color winner = m_game.m_state.getEnemyColor();
                LOG_INFO("{} team won the game.", utils::toString(winner));
                std::println("{} team won the game !", utils::toString(winner));

                return;
            }
            else if (status != GameStatus::ONGOING)
            {
                LOG_INFO("Game ended on a draw: {}", utils::toString(status));
                std::println("Game ended on a draw ({})", utils::toString(status));

                return;
            }
        }
    }
} // namespace console_runner