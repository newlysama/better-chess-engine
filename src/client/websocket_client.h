/**
 * @file      websocket_client.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief WebSocket client, used to play on the online server from the console.
 */

#ifndef WEBSOCKET_CLIENT_H_
#define WEBSOCKET_CLIENT_H_

#include <atomic>
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <cstdint>
#include <deque>
#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <thread>

namespace client
{
    /**
     * @struct Url
     * @brief A parsed WebSocket URL (ws://host[:port][/path]).
     */
    struct Url
    {
        std::string host; // Host name or address
        std::string port; // Port (80 by default)
        std::string path; // Path ("/" by default)
    };

    /**
     * @class WebSocketClient
     * @brief Connects to a WebSocket server, receives its messages on a network thread and sends text messages.
     *
     * @details
     * connect() is blocking. Once connected, every received message is given to the message handler,
     * and the closure to the close handler, both called from the client's network thread.
     * send() and close() can be called from any thread. Only "ws://" URLs are supported (no TLS).
     */
    class WebSocketClient
    {
      public:
        using MessageHandler = std::function<void(const std::string&)>;
        using CloseHandler = std::function<void(const std::string&)>;

        /**
         * @brief Constructor.
         *
         * @param [in] onMessage : called with each received text message
         * @param [in] onClose   : called with the reason when the connection is lost (not after close())
         */
        WebSocketClient(MessageHandler onMessage, CloseHandler onClose);

        /**
         * @brief Destructor : closes the connection and stops the network thread.
         */
        ~WebSocketClient() noexcept;

        WebSocketClient(const WebSocketClient&) = delete;
        WebSocketClient& operator=(const WebSocketClient&) = delete;

        /**
         * @brief Parse a WebSocket URL.
         *
         * @param [in] url : the URL (ws://host[:port][/path])
         * @return the parsed URL / error message if invalid
         */
        static std::expected<Url, std::string> parseUrl(std::string_view url);

        /**
         * @brief Connect to the server (blocking), then start receiving messages.
         *
         * @param [in] url : the server's URL (ws://host[:port][/path])
         * @return nothing / error message if the connection failed
         */
        std::expected<void, std::string> connect(std::string_view url);

        /**
         * @brief Queue a text message to send (thread-safe).
         *
         * @param [in] text : the message
         */
        void send(std::string text);

        /**
         * @brief Close the connection (thread-safe).
         */
        void close();

        /**
         * @brief Check if the connection is open.
         */
        inline bool isConnected() const noexcept
        {
            return m_connected;
        }

      private:
        void read();
        void onRead(boost::beast::error_code ec, std::size_t bytes);
        void write();
        void onWrite(boost::beast::error_code ec, std::size_t bytes);

        boost::asio::io_context m_ioc;                                  // Network thread's io_context
        boost::beast::websocket::stream<boost::beast::tcp_stream> m_ws; // WebSocket stream
        boost::beast::flat_buffer m_buffer;                             // Read buffer
        std::deque<std::string> m_writeQueue;                           // Messages to send
        std::thread m_thread;                                           // Network thread
        MessageHandler m_onMessage;                                     // Message handler
        CloseHandler m_onClose;                                         // Close handler
        std::atomic<bool> m_connected = false;                          // Whether the connection is open
        std::atomic<bool> m_closing = false;                            // Whether close() was called
    };

} // namespace client

#endif // WEBSOCKET_CLIENT_H_
