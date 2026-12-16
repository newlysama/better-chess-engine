/**
 * @file      server_runner.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Implementation of the online game server runner.
 */

#include "main/server_runner/server_runner.h"

#include <boost/asio.hpp>
#include <csignal>
#include <cstdlib>
#include <print>

#include "logging/logging.h"
#include "server/core/lobby.h"
#include "server/network/websocket_server.h"

namespace server_runner
{
    namespace asio = boost::asio;

    ServerRunner::ServerRunner(std::string address, uint16_t port) noexcept
        : m_address(std::move(address))
        , m_port(port)
    {
    }

    int ServerRunner::run() noexcept
    {
        try
        {
            // The engine's searches would flood the logs in debug builds (one line per explored move)
            logging::get_logger()->set_level(spdlog::level::warn);

            // Single thread : the lobby is never accessed concurrently
            asio::io_context ioc{1};
            server::core::Lobby lobby;

            const asio::ip::tcp::endpoint endpoint{asio::ip::make_address(m_address), m_port};
            server::network::WebSocketServer server{ioc, endpoint, lobby};

            // Stop on SIGINT / SIGTERM
            asio::signal_set signals{ioc, SIGINT, SIGTERM};
            signals.async_wait([&ioc](const boost::system::error_code&, [[maybe_unused]] int signal) {
                SERVER_LOG_INFO("Received signal {}, stopping the server", signal);
                ioc.stop();
            });

            server.run();
            std::println("Server listening on ws://{}:{} (health check: GET /health)", m_address, server.getPort());

            ioc.run();

            SERVER_LOG_INFO("Server stopped");
            std::println("Server stopped");
            return EXIT_SUCCESS;
        }
        catch (const std::exception& e)
        {
            SERVER_LOG_CRITICAL("Server error: {}", e.what());
            std::println("Server error: {}", e.what());
            return EXIT_FAILURE;
        }
    }

} // namespace server_runner
