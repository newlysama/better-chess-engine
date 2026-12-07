/**
 * @file      server_runner.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Runs the online game server.
 */

#ifndef SERVER_RUNNER_H_
#define SERVER_RUNNER_H_

#include <cstdint>
#include <string>

namespace server_runner
{
    /**
     * @class ServerRunner
     * @brief Runs the online game server until SIGINT / SIGTERM.
     */
    class ServerRunner
    {
      public:
        /**
         * @brief Constructor.
         *
         * @param [in] address : the address to listen on
         * @param [in] port    : the port to listen on
         */
        ServerRunner(std::string address, uint16_t port) noexcept;

        /**
         * @brief Default destructor.
         */
        ~ServerRunner() noexcept = default;

        /**
         * @brief Run the server, returns when it is stopped.
         *
         * @return int : the program's exit code
         */
        int run() noexcept;

      private:
        std::string m_address; // Address to listen on
        uint16_t m_port;       // Port to listen on
    };

} // namespace server_runner

#endif // SERVER_RUNNER_H_
