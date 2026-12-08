/**
 * @file      online_runner.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Plays on the online server from the console.
 */

#ifndef ONLINE_RUNNER_H_
#define ONLINE_RUNNER_H_

#include <atomic>
#include <mutex>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "client/websocket_client.h"

namespace online_runner
{
    /**
     * @class OnlineRunner
     * @brief Connects to the online server and plays from the console, with the console UI.
     *
     * @details
     * The main thread reads the user's commands and sends them to the server. The server's messages
     * are handled on the client's network thread : the board is rendered again as soon as a new
     * state is received (the opponent's moves included). Both threads share the room's state
     * through a mutex.
     */
    class OnlineRunner
    {
      public:
        /**
         * @brief Constructor.
         *
         * @param [in] url   : the server's URL (ws://host[:port])
         * @param [in] name  : the player's name, if any
         * @param [in] token : a previous session token, to get back in a game, if any
         */
        OnlineRunner(std::string url, std::optional<std::string> name, std::optional<std::string> token) noexcept;

        /**
         * @brief Default destructor.
         */
        ~OnlineRunner() noexcept = default;

        /**
         * @brief Connect and play until the user quits or the connection is lost.
         *
         * @return int : the program's exit code
         */
        int run() noexcept;

      private:
        /*----------------------------------------*
         *     NETWORK THREAD (server messages)   *
         *----------------------------------------*/

        /**
         * @brief Handle a message received from the server.
         *
         * @param [in] text : the JSON message
         */
        void onMessage(const std::string& text) noexcept;

        /**
         * @brief Handle the loss of the connection.
         *
         * @param [in] reason : why the connection was lost
         */
        void onClose(const std::string& reason) noexcept;

        /*----------------------------------------*
         *        MAIN THREAD (user input)        *
         *----------------------------------------*/

        /**
         * @brief Handle a command entered by the user.
         *
         * @param [in] line : the user's input
         * @return bool : false if the user quits
         */
        bool handleCommand(const std::string& line) noexcept;

        /**
         * @brief Check a move entered by the user, ask the promotion piece if needed, and send it.
         *
         * @param [in] input : the move (ex: "e2e4", "E2E4", "e7e8q")
         */
        void sendMove(const std::string& input) noexcept;

        /**
         * @brief Ask the user for a promotion piece.
         *
         * @return std::optional<char> : the piece's UCI letter (q, r, b, n), or nothing if the input is closed
         */
        std::optional<char> askPromotion() const noexcept;

        /**
         * @brief Send a message to the server.
         */
        void send(const nlohmann::json& message) noexcept;

        /*----------------------------------------*
         *               RENDERING                *
         *----------------------------------------*/

        /**
         * @brief Render the board and the room's infos. The caller must hold m_mutex.
         */
        void render() noexcept;

        /**
         * @brief Print the available commands. The caller must hold m_mutex.
         */
        void printPrompt() const noexcept;

        std::string m_url;                    // Server's URL
        std::optional<std::string> m_name;    // Requested name
        std::optional<std::string> m_token;   // Session token
        mutable std::mutex m_mutex;           // Protects the fields below, and stdout
        std::optional<std::string> m_role;    // "white", "black" or "spectator" when in a room
        std::optional<nlohmann::json> m_room; // Last received room state
        std::atomic<bool> m_running = true;   // Whether the connection is still open

        // Declared last, so destroyed first : its network thread stops before the fields above are destroyed
        client::WebSocketClient m_client; // Connection to the server
    };

} // namespace online_runner

#endif // ONLINE_RUNNER_H_
