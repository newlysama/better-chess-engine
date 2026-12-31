/**
 * @file      websocket_server.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief WebSocket server : accepts connections and routes messages between sessions and the lobby.
 */

#ifndef WEBSOCKET_SERVER_H_
#define WEBSOCKET_SERVER_H_

#include <boost/asio.hpp>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/core/lobby.h"
#include "server/network/engine_pool.h"
#include "server/network/session.h"

namespace server::network
{
    /**
     * @class WebSocketServer
     * @brief Accepts the connections, forwards their messages to the lobby and sends its answers.
     *
     * @details
     * Every handler runs on a single-threaded io_context, so the lobby is never accessed concurrently.
     * Inactive rooms are purged every PURGE_INTERVAL, the clocks are checked every CLOCK_INTERVAL. The engine's moves
     * are searched by an EnginePool, whose results come back to the io_context.
     */
    class WebSocketServer
    {
      public:
        static constexpr std::chrono::seconds PURGE_INTERVAL{60};
        static constexpr std::chrono::milliseconds CLOCK_INTERVAL{100};

        /**
         * @brief Constructor : opens the listening socket.
         * Throws boost::system::system_error if the endpoint can't be bound.
         *
         * @param [in] ioc      : the io_context running the server (single thread)
         * @param [in] endpoint : the address and port to listen on
         * @param [in] lobby    : the lobby handling the messages
         * @param [in] engineThreads : threads searching the engine's moves (0 : one per core but one)
         */
        WebSocketServer(boost::asio::io_context& ioc, const boost::asio::ip::tcp::endpoint& endpoint,
                        core::Lobby& lobby, std::size_t engineThreads = 0);

        /**
         * @brief Default destructor.
         */
        ~WebSocketServer() noexcept = default;

        /**
         * @brief Start accepting connections and purging inactive rooms.
         */
        void run();

        /**
         * @brief Get the port the server listens on (useful when bound to port 0).
         */
        unsigned short getPort() const;

        /**
         * @brief Called by a session once its WebSocket handshake succeeded.
         */
        void onSessionOpened(core::ConnectionId id, std::weak_ptr<Session> session);

        /**
         * @brief Called by a session for each received text message.
         */
        void onSessionMessage(core::ConnectionId id, std::string_view text);

        /**
         * @brief Called by a session when its connection is closed.
         */
        void onSessionClosed(core::ConnectionId id);

      private:
        void accept();
        void onAccept(boost::beast::error_code ec, boost::asio::ip::tcp::socket socket);
        void schedulePurge();
        void scheduleClocks();

        /**
         * @brief Send the lobby's messages to their recipients.
         */
        void dispatch(std::vector<core::Outgoing>&& messages);

        /**
         * @brief Hand the engine's moves requested by the lobby to the engine pool.
         */
        void submitEngineRequests();

        boost::asio::io_context& m_ioc;                                            // Server's io_context
        boost::asio::ip::tcp::acceptor m_acceptor;                                 // Listening socket
        boost::asio::steady_timer m_purgeTimer;                                    // Purge timer
        boost::asio::steady_timer m_clockTimer;                                    // Clocks timer
        core::Lobby& m_lobby;                                                      // Lobby
        std::unordered_map<core::ConnectionId, std::weak_ptr<Session>> m_sessions; // Opened sessions
        core::ConnectionId m_nextId = 1;                                           // Next connection's id
        EnginePool m_enginePool; // Engine's searches (last : its threads stop before the rest is destroyed)
    };

} // namespace server::network

#endif // WEBSOCKET_SERVER_H_
