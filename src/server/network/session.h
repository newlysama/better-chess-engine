/**
 * @file      session.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief A client connection : HTTP request, WebSocket handshake, then messages.
 */

#ifndef SESSION_H_
#define SESSION_H_

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <deque>
#include <memory>
#include <string>

#include "server/core/lobby.h"

namespace server::network
{
    class WebSocketServer;

    /**
     * @class Session
     * @brief Handles one client connection.
     *
     * @details
     * Reads the first HTTP request : a WebSocket upgrade starts the session, any other request
     * gets a plain HTTP answer (GET /health -> 200, anything else -> 404) and the connection closes.
     * Once upgraded, each received text message is forwarded to the server, and messages to send
     * are queued and written one at a time.
     */
    class Session : public std::enable_shared_from_this<Session>
    {
      public:
        static constexpr std::size_t MAX_MESSAGE_SIZE = 4096; // Maximum received message size (bytes)
        static constexpr std::size_t MAX_WRITE_QUEUE = 256;   // Maximum pending messages before closing

        /**
         * @brief Constructor.
         *
         * @param [in] socket : the accepted socket
         * @param [in] server : the server owning the session
         * @param [in] id     : the connection's id
         */
        Session(boost::asio::ip::tcp::socket&& socket, WebSocketServer& server, core::ConnectionId id);

        /**
         * @brief Default destructor.
         */
        ~Session() noexcept = default;

        /**
         * @brief Start reading the HTTP request.
         */
        void run();

        /**
         * @brief Queue a text message to send.
         *
         * @param [in] payload : the message
         */
        void send(std::string payload);

        /**
         * @brief Close the WebSocket connection.
         */
        void close();

      private:
        void readRequest();
        void onReadRequest(boost::beast::error_code ec, std::size_t bytes);
        void onAccept(boost::beast::error_code ec);
        void read();
        void onRead(boost::beast::error_code ec, std::size_t bytes);
        void write();
        void onWrite(boost::beast::error_code ec, std::size_t bytes);

        /**
         * @brief Answer a plain HTTP request, then close the connection.
         */
        void answerHttp();

        boost::beast::websocket::stream<boost::beast::tcp_stream> m_ws;         // WebSocket stream
        boost::beast::flat_buffer m_buffer;                                     // Read buffer
        boost::beast::http::request<boost::beast::http::string_body> m_request; // First HTTP request
        std::deque<std::string> m_writeQueue;                                   // Messages to send
        WebSocketServer& m_server;                                              // Owning server
        core::ConnectionId m_id;                                                // Connection's id
        bool m_closing = false;                                                 // Whether the session closes
    };

} // namespace server::network

#endif // SESSION_H_
