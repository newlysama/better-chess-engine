/**
 * @file      websocket_client.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief WebSocketClient class implementation.
 */

#include "client/websocket_client.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <format>

#include "logging/logging.h"

namespace client
{
    namespace beast = boost::beast;
    namespace websocket = boost::beast::websocket;
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;

    WebSocketClient::WebSocketClient(MessageHandler onMessage, CloseHandler onClose)
        : m_ws(m_ioc)
        , m_onMessage(std::move(onMessage))
        , m_onClose(std::move(onClose))
    {
    }

    WebSocketClient::~WebSocketClient() noexcept
    {
        this->close();

        if (m_thread.joinable())
        {
            m_thread.join();
        }
    }

    std::expected<Url, std::string> WebSocketClient::parseUrl(std::string_view url)
    {
        constexpr std::string_view SCHEME = "ws://";

        if (!url.starts_with(SCHEME))
        {
            return std::unexpected(std::format("Invalid server URL: {} (expected ws://host[:port][/path])", url));
        }

        std::string_view rest = url.substr(SCHEME.size());

        // Split the authority (host[:port]) and the path
        const std::size_t slash = rest.find('/');
        std::string_view authority = rest.substr(0, slash);
        Url parsed{
            .host = "", .port = "80", .path = slash == std::string_view::npos ? "/" : std::string{rest.substr(slash)}};

        const std::size_t colon = authority.rfind(':');
        if (colon != std::string_view::npos)
        {
            parsed.port = std::string{authority.substr(colon + 1)};
            authority = authority.substr(0, colon);

            if (parsed.port.empty() ||
                !std::ranges::all_of(parsed.port, [](unsigned char c) { return std::isdigit(c); }))
            {
                return std::unexpected(std::format("Invalid port in server URL: {}", url));
            }
        }

        if (authority.empty())
        {
            return std::unexpected(std::format("Missing host in server URL: {}", url));
        }

        parsed.host = std::string{authority};
        return parsed;
    }

    std::expected<void, std::string> WebSocketClient::connect(std::string_view url)
    {
        std::expected<Url, std::string> parsed = parseUrl(url);
        if (!parsed)
        {
            return std::unexpected(parsed.error());
        }

        try
        {
            tcp::resolver resolver{m_ioc};
            auto endpoints = resolver.resolve(parsed->host, parsed->port);

            beast::get_lowest_layer(m_ws).connect(endpoints);

            // Handshake and close timeouts : don't hang on an unresponsive server
            m_ws.set_option(
                websocket::stream_base::timeout{std::chrono::seconds(10), websocket::stream_base::none(), true});
            m_ws.handshake(std::format("{}:{}", parsed->host, parsed->port), parsed->path);
        }
        catch (const boost::system::system_error& e)
        {
            return std::unexpected(std::format("Could not connect to {}: {}", url, e.code().message()));
        }

        m_connected = true;
        LOG_INFO("Connected to {}", url);

        this->read();
        m_thread = std::thread([this] { m_ioc.run(); });

        return std::expected<void, std::string>{};
    }

    void WebSocketClient::send(std::string text)
    {
        asio::post(m_ioc, [this, text = std::move(text)]() mutable {
            if (!m_connected)
            {
                return;
            }

            m_writeQueue.push_back(std::move(text));

            // A write is already in progress
            if (m_writeQueue.size() > 1)
            {
                return;
            }

            this->write();
        });
    }

    void WebSocketClient::close()
    {
        if (m_closing.exchange(true))
        {
            return;
        }

        asio::post(m_ioc, [this] {
            if (!m_connected)
            {
                return;
            }

            // The pending read ends once the close handshake is done (or timed out)
            m_ws.async_close(websocket::close_code::normal, [](beast::error_code) {});
        });
    }

    void WebSocketClient::read()
    {
        m_ws.async_read(m_buffer, beast::bind_front_handler(&WebSocketClient::onRead, this));
    }

    void WebSocketClient::onRead(beast::error_code ec, [[maybe_unused]] std::size_t bytes)
    {
        if (ec)
        {
            m_connected = false;
            LOG_INFO("Connection closed: {}", ec.message());

            if (!m_closing)
            {
                m_onClose(ec == websocket::error::closed ? "closed by the server" : ec.message());
            }

            return;
        }

        std::string text = beast::buffers_to_string(m_buffer.data());
        m_buffer.consume(m_buffer.size());

        m_onMessage(text);

        this->read();
    }

    void WebSocketClient::write()
    {
        m_ws.text(true);
        m_ws.async_write(asio::buffer(m_writeQueue.front()),
                         beast::bind_front_handler(&WebSocketClient::onWrite, this));
    }

    void WebSocketClient::onWrite(beast::error_code ec, [[maybe_unused]] std::size_t bytes)
    {
        if (ec)
        {
            // The read loop reports the closure
            m_writeQueue.clear();
            return;
        }

        m_writeQueue.pop_front();

        if (!m_writeQueue.empty())
        {
            this->write();
        }
    }

} // namespace client
