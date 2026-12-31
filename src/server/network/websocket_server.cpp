/**
 * @file      websocket_server.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief WebSocketServer class implementation.
 */

#include "server/network/websocket_server.h"

#include "logging/logging.h"

namespace server::network
{
    namespace beast = boost::beast;
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;

    WebSocketServer::WebSocketServer(asio::io_context& ioc, const tcp::endpoint& endpoint, core::Lobby& lobby,
                                     std::size_t engineThreads)
        : m_ioc(ioc)
        , m_acceptor(ioc)
        , m_purgeTimer(ioc)
        , m_clockTimer(ioc)
        , m_lobby(lobby)
        , m_enginePool(ioc, engineThreads,
                       [this](const std::string& code, std::uint64_t id, std::optional<std::string> uci) {
                           this->dispatch(m_lobby.onEngineMove(code, id, std::move(uci)));
                           this->submitEngineRequests();
                       })
    {
        m_acceptor.open(endpoint.protocol());
        m_acceptor.set_option(asio::socket_base::reuse_address(true));
        m_acceptor.bind(endpoint);
        m_acceptor.listen(asio::socket_base::max_listen_connections);
    }

    void WebSocketServer::run()
    {
        SERVER_LOG_INFO("Server listening on {}:{}", m_acceptor.local_endpoint().address().to_string(),
                        this->getPort());

        this->accept();
        this->schedulePurge();
        this->scheduleClocks();
    }

    unsigned short WebSocketServer::getPort() const
    {
        return m_acceptor.local_endpoint().port();
    }

    void WebSocketServer::onSessionOpened(core::ConnectionId id, std::weak_ptr<Session> session)
    {
        m_sessions[id] = std::move(session);
    }

    void WebSocketServer::onSessionMessage(core::ConnectionId id, std::string_view text)
    {
        this->dispatch(m_lobby.onMessage(id, text));
        this->submitEngineRequests();
    }

    void WebSocketServer::onSessionClosed(core::ConnectionId id)
    {
        if (m_sessions.erase(id) == 0)
        {
            return;
        }

        SERVER_LOG_DEBUG("Connection {} closed ({} connections left)", id, m_sessions.size());
        this->dispatch(m_lobby.onDisconnect(id));
    }

    void WebSocketServer::accept()
    {
        m_acceptor.async_accept(m_ioc, beast::bind_front_handler(&WebSocketServer::onAccept, this));
    }

    void WebSocketServer::onAccept(beast::error_code ec, tcp::socket socket)
    {
        if (ec)
        {
            SERVER_LOG_ERROR("Accept failed: {}", ec.message());
        }
        else
        {
            std::make_shared<Session>(std::move(socket), *this, m_nextId++)->run();
        }

        this->accept();
    }

    void WebSocketServer::schedulePurge()
    {
        m_purgeTimer.expires_after(PURGE_INTERVAL);
        m_purgeTimer.async_wait([this](beast::error_code ec) {
            if (ec)
            {
                return;
            }

            std::size_t removed = m_lobby.purge(core::Clock::now());
            if (removed > 0)
            {
                SERVER_LOG_INFO("Purged {} inactive rooms ({} rooms left)", removed, m_lobby.getRoomsCount());
            }

            this->schedulePurge();
        });
    }

    void WebSocketServer::scheduleClocks()
    {
        m_clockTimer.expires_after(CLOCK_INTERVAL);
        m_clockTimer.async_wait([this](beast::error_code ec) {
            if (ec)
            {
                return;
            }

            this->dispatch(m_lobby.checkClocks(core::Clock::now()));
            this->scheduleClocks();
        });
    }

    void WebSocketServer::submitEngineRequests()
    {
        for (core::EngineRequest& request : m_lobby.takeEngineRequests())
        {
            m_enginePool.submit(std::move(request));
        }
    }

    void WebSocketServer::dispatch(std::vector<core::Outgoing>&& messages)
    {
        for (core::Outgoing& message : messages)
        {
            auto it = m_sessions.find(message.connection);
            if (it == m_sessions.end())
            {
                continue;
            }

            if (std::shared_ptr<Session> session = it->second.lock())
            {
                session->send(std::move(message.payload));
            }
        }
    }

} // namespace server::network
