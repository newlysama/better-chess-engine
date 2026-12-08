/**
 * @file      online_runner.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Implementation of the online game loop in console mode.
 */

#include "main/online_runner/online_runner.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <format>
#include <iostream>
#include <print>
#include <sstream>
#include <vector>

#include "engine/game/game.h"
#include "logging/logging.h"
#include "ui/console/console_ui.h"
#include "utils/enums_to_string.h"
#include "utils/utils.h"

namespace online_runner
{
    using nlohmann::json;
    using ui::console::ConsoleUI;
    using namespace engine::core;
    using namespace engine::game;

    namespace
    {
        /**
         * @brief Lowercase a string.
         */
        std::string toLower(std::string text)
        {
            std::ranges::transform(text, text.begin(), [](unsigned char c) { return std::tolower(c); });
            return text;
        }

        /**
         * @brief Split a line into whitespace separated words.
         */
        std::vector<std::string> split(const std::string& line)
        {
            std::vector<std::string> words;
            std::istringstream iss(line);
            std::string word;

            while (iss >> word)
            {
                words.push_back(word);
            }

            return words;
        }

        /**
         * @brief Get the opponent's color name.
         */
        std::string opponentOf(const std::string& color)
        {
            return color == "white" ? "black" : "white";
        }

        /**
         * @brief Uppercase the first letter of a color name ("white" -> "White").
         */
        std::string capitalize(std::string text)
        {
            if (!text.empty())
            {
                text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
            }

            return text;
        }

        /**
         * @brief Readable version of an end reason.
         */
        std::string reasonToText(std::string reason)
        {
            std::ranges::replace(reason, '_', ' ');
            return reason;
        }
    } // namespace

    OnlineRunner::OnlineRunner(std::string url, std::optional<std::string> name,
                               std::optional<std::string> token) noexcept
        : m_url(std::move(url))
        , m_name(std::move(name))
        , m_token(std::move(token))
        , m_client([this](const std::string& text) { this->onMessage(text); },
                   [this](const std::string& reason) { this->onClose(reason); })
    {
    }

    int OnlineRunner::run() noexcept
    {
        ConsoleUI::loadHeader();

        std::println("Connecting to {}...", m_url);

        std::expected<void, std::string> connected = m_client.connect(m_url);
        if (!connected)
        {
            std::println("{}", connected.error());
            return EXIT_FAILURE;
        }

        json hello{
            {"type", "hello"}
        };
        if (m_name.has_value())
        {
            hello["name"] = m_name.value();
        }
        if (m_token.has_value())
        {
            hello["token"] = m_token.value();
        }
        this->send(hello);

        std::string line;
        while (m_running && std::getline(std::cin, line))
        {
            if (!m_running || !this->handleCommand(line))
            {
                break;
            }
        }

        if (m_running)
        {
            m_client.close();
        }

        std::println("Leaving the online game.");
        return EXIT_SUCCESS;
    }

    /*----------------------------------------*
     *     NETWORK THREAD (server messages)   *
     *----------------------------------------*/

    void OnlineRunner::onMessage(const std::string& text) noexcept
    {
        json message = json::parse(text, nullptr, false);
        if (message.is_discarded() || !message.is_object())
        {
            LOG_WARN("Invalid message from the server: {}", text);
            return;
        }

        std::lock_guard lock(m_mutex);
        const std::string type = message.value("type", "");

        if (type == "welcome")
        {
            m_token = message.value("token", "");
            std::println("\nConnected as {}.", message.value("name", ""));
            std::println("To come back to your game later, use: --token {}", m_token.value());

            if (!m_role.has_value())
            {
                this->printPrompt();
            }
        }
        else if (type == "room_joined")
        {
            m_role = message.value("role", "");
            std::println("\nJoined room {} as {}.", message.value("code", ""), m_role.value());
        }
        else if (type == "room_left")
        {
            m_role.reset();
            m_room.reset();
            std::println("\nYou left the room.");
            this->printPrompt();
        }
        else if (type == "state")
        {
            m_room = message["room"];
            this->render();
        }
        else if (type == "error")
        {
            std::println("\nError: {}", message.value("message", ""));
            this->printPrompt();
        }
    }

    void OnlineRunner::onClose(const std::string& reason) noexcept
    {
        std::lock_guard lock(m_mutex);
        m_running = false;

        std::println("\nConnection to the server lost ({}). Press Enter to quit.", reason);
    }

    /*----------------------------------------*
     *        MAIN THREAD (user input)        *
     *----------------------------------------*/

    bool OnlineRunner::handleCommand(const std::string& line) noexcept
    {
        std::vector<std::string> words = split(line);

        if (words.empty())
        {
            std::lock_guard lock(m_mutex);
            this->printPrompt();
            return true;
        }

        const std::string command = toLower(words[0]);
        const std::string argument = words.size() > 1 ? words[1] : "";

        if (command == "quit" || command == "exit")
        {
            return false;
        }

        // Lobby commands : the server leaves the current room if possible
        if (command == "create")
        {
            this->send({
                {"type",  "create_room"                                  },
                {"color", argument.empty() ? "random" : toLower(argument)}
            });
            return true;
        }

        if (command == "join" || command == "watch")
        {
            if (argument.empty())
            {
                std::lock_guard lock(m_mutex);
                std::println("Usage: {} <code>", command);
                this->printPrompt();
                return true;
            }

            this->send({
                {"type", "join_room"                               },
                {"code", argument                                  },
                {"as",   command == "join" ? "player" : "spectator"}
            });
            return true;
        }

        std::optional<std::string> role;
        std::optional<std::string> drawOffer;
        {
            std::lock_guard lock(m_mutex);
            role = m_role;

            if (m_room.has_value() && (*m_room)["drawOffer"].is_string())
            {
                drawOffer = (*m_room)["drawOffer"].get<std::string>();
            }
        }

        if (!role.has_value())
        {
            std::lock_guard lock(m_mutex);
            std::println("Unknown command: {}", line);
            this->printPrompt();
            return true;
        }

        // Room commands
        if (command == "board")
        {
            std::lock_guard lock(m_mutex);
            this->render();
        }
        else if (command == "leave")
        {
            this->send({
                {"type", "leave_room"}
            });
        }
        else if (command == "resign")
        {
            this->send({
                {"type", "resign"}
            });
        }
        else if (command == "draw")
        {
            // Accept the opponent's offer, or make one
            const bool accept = drawOffer.has_value() && drawOffer.value() == opponentOf(role.value());
            this->send({
                {"type", accept ? "accept_draw" : "offer_draw"}
            });
        }
        else if (command == "decline")
        {
            this->send({
                {"type", "decline_draw"}
            });
        }
        else if (command == "claim")
        {
            this->send({
                {"type", "claim_draw"}
            });
        }
        else if (command.size() == 4 || command.size() == 5)
        {
            this->sendMove(command);
        }
        else
        {
            std::lock_guard lock(m_mutex);
            std::println("Unknown command: {}", line);
            this->printPrompt();
        }

        return true;
    }

    void OnlineRunner::sendMove(const std::string& input) noexcept
    {
        std::string fen;
        {
            std::lock_guard lock(m_mutex);

            std::string error;
            if (!m_room.has_value() || (m_role != "white" && m_role != "black"))
            {
                error = std::format("Unknown command: {}", input);
            }
            else if ((*m_room)["phase"] != "playing")
            {
                error = "The game is not running";
            }
            else if ((*m_room)["sideToMove"] != m_role.value())
            {
                error = "It is not your turn";
            }

            if (!error.empty())
            {
                std::println("{}", error);
                this->printPrompt();
                return;
            }

            fen = (*m_room)["fen"].get<std::string>();
        }

        // Check the move locally, for immediate feedback and to ask the promotion piece
        try
        {
            const Game game{fen};
            std::expected<Move, std::string> move = game.parseUciMove(input);

            // A pawn reaching the last rank : ask the promotion piece
            if (!move && input.size() == 4 && std::ranges::any_of(game.m_moveList, [&input](const Move& legal) {
                    return legal.isPromotion() && legal.toUci().starts_with(input);
                }))
            {
                std::optional<char> piece = this->askPromotion();
                if (!piece.has_value())
                {
                    return;
                }

                move = game.parseUciMove(input + piece.value());
            }

            if (!move)
            {
                std::lock_guard lock(m_mutex);
                std::println("{}", move.error());
                this->printPrompt();
                return;
            }

            this->send({
                {"type", "move"       },
                {"uci",  move->toUci()}
            });
        }
        catch (const std::invalid_argument& e)
        {
            LOG_ERROR("Invalid FEN received from the server: {} ({})", fen, e.what());
        }
    }

    std::optional<char> OnlineRunner::askPromotion() const noexcept
    {
        std::string promotion;

        {
            std::lock_guard lock(m_mutex);
            std::print("Select a promotion type (queen, rook, bishop or knight): ");
            std::fflush(stdout);
        }

        while (std::getline(std::cin, promotion))
        {
            Piece piece = utils::fromString(toLower(promotion));

            if (piece == Piece::QUEEN || piece == Piece::ROOK || piece == Piece::BISHOP || piece == Piece::KNIGHT)
            {
                return utils::pieceToFenChar(Color::BLACK, piece);
            }

            std::lock_guard lock(m_mutex);
            std::print("Please enter a valid piece (queen, rook, bishop or knight): ");
            std::fflush(stdout);
        }

        return std::nullopt;
    }

    void OnlineRunner::send(const json& message) noexcept
    {
        m_client.send(message.dump());
    }

    /*----------------------------------------*
     *               RENDERING                *
     *----------------------------------------*/

    void OnlineRunner::render() noexcept
    {
        if (!m_room.has_value())
        {
            return;
        }

        const json& room = m_room.value();

        try
        {
            Game game{room["fen"].get<std::string>()};
            ConsoleUI::RenderState(game.m_state);
        }
        catch (const std::exception& e)
        {
            LOG_ERROR("Invalid state received from the server: {}", e.what());
            return;
        }

        // Players
        for (const std::string color : {"white", "black"})
        {
            const json& player = room["players"][color];
            std::string description = "waiting for a player...";

            if (player.is_object())
            {
                description = std::format("{}{}{}", player.value("name", ""), m_role == color ? " (you)" : "",
                                          player.value("connected", false) ? "" : " - disconnected");
            }

            std::println("            {:<16}: {}", capitalize(color), description);
        }

        std::println("            Room            : {} ({} spectator(s))", room.value("code", ""),
                     room.value("spectators", 0));

        const json& moves = room["moves"];
        if (!moves.empty())
        {
            std::println("            Last move       : {}", moves.back().get<std::string>());
        }

        std::println();

        // Game status
        const std::string phase = room.value("phase", "");

        if (phase == "waiting")
        {
            std::println("Waiting for an opponent: share the code {}", room.value("code", ""));
        }
        else if (phase == "finished")
        {
            const json& result = room["result"];
            const std::string reason = reasonToText(result.value("reason", ""));

            if (result["winner"].is_string())
            {
                std::println("Game over: {} wins by {}.", capitalize(result["winner"].get<std::string>()), reason);
            }
            else
            {
                std::println("Game over: draw by {}.", reason);
            }
        }
        else
        {
            if (room.value("check", false))
            {
                std::println("Check!");
            }

            if (room["drawOffer"].is_string())
            {
                const std::string offer = room["drawOffer"].get<std::string>();

                if (m_role == opponentOf(offer))
                {
                    std::println("Your opponent offers a draw: \"draw\" to accept, \"decline\" to refuse.");
                }
                else
                {
                    std::println("{} offers a draw.", capitalize(offer));
                }
            }

            if (room.value("canClaimDraw", false) && (m_role == "white" || m_role == "black"))
            {
                std::println("You can claim a draw (threefold repetition or 50 moves rule): \"claim\".");
            }
        }

        this->printPrompt();
    }

    void OnlineRunner::printPrompt() const noexcept
    {
        const bool player = m_role == "white" || m_role == "black";
        const std::string phase = m_room.has_value() ? m_room->value("phase", "") : "";

        if (!m_role.has_value())
        {
            std::print("Create a game (\"create [white|black|random]\") | Join (\"join <code>\") | "
                       "Watch (\"watch <code>\") | Quit (\"quit\"): ");
        }
        else if (!player)
        {
            std::print("Watching | Redraw (\"board\") | Leave (\"leave\") | Quit (\"quit\"): ");
        }
        else if (phase == "playing" && m_room->value("sideToMove", "") == m_role.value())
        {
            std::print("Your move (ex: \"E2E4\", \"e7e8q\") | Resign (\"resign\") | Draw (\"draw\") | "
                       "Claim (\"claim\") | Quit (\"quit\"): ");
        }
        else if (phase == "playing")
        {
            std::print("Waiting for your opponent's move | Resign (\"resign\") | Draw (\"draw\") | Quit (\"quit\"): ");
        }
        else if (phase == "waiting")
        {
            std::print("Leave (\"leave\") | Quit (\"quit\"): ");
        }
        else
        {
            std::print("New game (\"create\", \"join <code>\", \"watch <code>\") | Quit (\"quit\"): ");
        }

        std::fflush(stdout);
    }

} // namespace online_runner
