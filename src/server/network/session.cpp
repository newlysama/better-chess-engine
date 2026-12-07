/**
 * @file      session.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Session class implementation.
 */

#include "server/network/session.h"

#include <chrono>
#include <format>

#include "logging/logging.h"
#include "server/network/websocket_server.h"

namespace server::network
{
    namespace beast = boost::beast;
    namespace http = boost::beast::http;
    namespace websocket = boost::beast::websocket;
    namespace asio = boost::asio;

    Session::Session(asio::ip::tcp::socket&& socket, WebSocketServer& server, core::ConnectionId id)
        : m_ws(std::move(socket))
        , m_server(server)
        , m_id(id)
    {
    }

    void Session::run()
    {
        asio::dispatch(m_ws.get_executor(), beast::bind_front_handler(&Session::readRequest, shared_from_this()));
    }

    void Session::readRequest()
    {
        beast::get_lowest_layer(m_ws).expires_after(std::chrono::seconds(30));

        http::async_read(beast::get_lowest_layer(m_ws), m_buffer, m_request,
                         beast::bind_front_handler(&Session::onReadRequest, shared_from_this()));
    }

    void Session::onReadRequest(beast::error_code ec, [[maybe_unused]] std::size_t bytes)
    {
        if (ec)
        {
            return;
        }

        if (!websocket::is_upgrade(m_request))
        {
            this->answerHttp();
            return;
        }

        // The WebSocket stream handles its own timeouts (handshake, idle pings)
        beast::get_lowest_layer(m_ws).expires_never();
        m_ws.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
        m_ws.read_message_max(MAX_MESSAGE_SIZE);

        m_ws.async_accept(m_request, beast::bind_front_handler(&Session::onAccept, shared_from_this()));
    }

    void Session::answerHttp()
    {
        SERVER_LOG_DEBUG("Connection {}: HTTP {} {}", m_id, std::string_view{m_request.method_string()},
                         std::string_view{m_request.target()});

        auto response = std::make_shared<http::response<http::string_body>>();
        response->version(m_request.version());
        response->keep_alive(false);
        response->set(http::field::content_type, "text/plain");

        if (m_request.method() == http::verb::get && m_request.target() == "/health")
        {
            response->result(http::status::ok);
            response->body() = "ok";
        }
        else
        {
            response->result(http::status::not_found);
            response->body() = "not found";
        }

        response->prepare_payload();

        http::async_write(
            beast::get_lowest_layer(m_ws), *response,
            [self = shared_from_this(), response](beast::error_code, std::size_t) {
                beast::error_code ignored;
                beast::get_lowest_layer(self->m_ws).socket().shutdown(asio::ip::tcp::socket::shutdown_send, ignored);
            });
    }

    void Session::onAccept(beast::error_code ec)
    {
        if (ec)
        {
            SERVER_LOG_WARN("Connection {}: WebSocket handshake failed: {}", m_id, ec.message());
            return;
        }

        // Behind a reverse proxy, the client's address is given by X-Forwarded-For
        beast::error_code endpointError;
        auto remote = beast::get_lowest_layer(m_ws).socket().remote_endpoint(endpointError);
        auto forwarded = m_request.find("X-Forwarded-For");

        SERVER_LOG_INFO(
            "Connection {} opened from {}{}", m_id, endpointError ? "unknown" : remote.address().to_string(),
            forwarded != m_request.end() ? std::format(" (forwarded for {})", std::string_view{forwarded->value()})
                                         : "");

        m_buffer.clear();
        m_server.onSessionOpened(m_id, weak_from_this());

        this->read();
    }

    void Session::read()
    {
        m_ws.async_read(m_buffer, beast::bind_front_handler(&Session::onRead, shared_from_this()));
    }

    void Session::onRead(beast::error_code ec, [[maybe_unused]] std::size_t bytes)
    {
        if (ec)
        {
            if (ec != websocket::error::closed)
            {
                SERVER_LOG_DEBUG("Connection {} lost: {}", m_id, ec.message());
            }

            m_server.onSessionClosed(m_id);
            return;
        }

        if (m_ws.got_text())
        {
            std::string text = beast::buffers_to_string(m_buffer.data());
            m_buffer.consume(m_buffer.size());

            m_server.onSessionMessage(m_id, text);
        }
        else
        {
            m_buffer.consume(m_buffer.size());
            SERVER_LOG_DEBUG("Connection {}: binary message refused", m_id);
            this->send(R"({"type":"error","message":"Binary messages are not supported"})");
        }

        // The session was closed while handling the message : no read is pending to report it
        if (m_closing)
        {
            m_server.onSessionClosed(m_id);
            return;
        }

        this->read();
    }

    void Session::send(std::string payload)
    {
        if (m_closing)
        {
            return;
        }

        // The client does not read its messages : drop it
        if (m_writeQueue.size() >= MAX_WRITE_QUEUE)
        {
            SERVER_LOG_WARN("Connection {}: too many pending messages, closing", m_id);
            this->close();
            return;
        }

        m_writeQueue.push_back(std::move(payload));

        // A write is already in progress
        if (m_writeQueue.size() > 1)
        {
            return;
        }

        this->write();
    }

    void Session::write()
    {
        m_ws.text(true);
        m_ws.async_write(asio::buffer(m_writeQueue.front()),
                         beast::bind_front_handler(&Session::onWrite, shared_from_this()));
    }

    void Session::onWrite(beast::error_code ec, [[maybe_unused]] std::size_t bytes)
    {
        if (ec)
        {
            // The read loop detects the closed connection
            m_writeQueue.clear();
            return;
        }

        m_writeQueue.pop_front();

        if (!m_writeQueue.empty())
        {
            this->write();
        }
    }

    void Session::close()
    {
        if (m_closing)
        {
            return;
        }

        m_closing = true;

        // Closing the socket cancels the pending operations, the read loop then reports the closure
        beast::error_code ignored;
        beast::get_lowest_layer(m_ws).socket().close(ignored);
    }

} // namespace server::network
