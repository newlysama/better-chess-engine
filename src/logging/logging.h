/**
 * @file      logging.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Logging system management.
 */

#ifndef LOGGING_H_
#define LOGGING_H_

#include <memory>
#include <spdlog/spdlog.h>

namespace logging
{

    /**
     * @brief Initialize logger.
     *
     * @details
     * Initialize its sinks, level, output.
     * If we build in release mode, log in log files defined in src/conf/const.h.
     * If we are in any other mode, log in stdout.
     */
    void init_logger();

    /**
     * @brief Allows logger access
     */
    std::shared_ptr<spdlog::logger> get_logger();

    /**
     * @brief Initialize the online server's logger.
     *
     * @details
     * Separated from the engine's logger, whose info logs (one per move made) are compiled out in release.
     * The server's logs are filtered at runtime instead, so its info logs (connections, rooms, results)
     * are kept in release, where they are written to stdout and to rotating files defined in src/conf/paths.h.
     * In test mode, they are only written to the files. In any other mode, they are printed in stdout.
     */
    void init_server_logger();

    /**
     * @brief Allows server logger access
     */
    std::shared_ptr<spdlog::logger> get_server_logger();

} // namespace logging

#define LOG_DEBUG(...)    SPDLOG_LOGGER_DEBUG(logging::get_logger(), __VA_ARGS__)
#define LOG_INFO(...)     SPDLOG_LOGGER_INFO(logging::get_logger(), __VA_ARGS__)
#define LOG_WARN(...)     SPDLOG_LOGGER_WARN(logging::get_logger(), __VA_ARGS__)
#define LOG_ERROR(...)    SPDLOG_LOGGER_ERROR(logging::get_logger(), __VA_ARGS__)
#define LOG_CRITICAL(...) SPDLOG_LOGGER_CRITICAL(logging::get_logger(), __VA_ARGS__)

// Server logs : filtered at runtime, never compiled out
#define SERVER_LOG(level, ...)                                                                                     \
    logging::get_server_logger()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, level, __VA_ARGS__)

#define SERVER_LOG_DEBUG(...)    SERVER_LOG(spdlog::level::debug, __VA_ARGS__)
#define SERVER_LOG_INFO(...)     SERVER_LOG(spdlog::level::info, __VA_ARGS__)
#define SERVER_LOG_WARN(...)     SERVER_LOG(spdlog::level::warn, __VA_ARGS__)
#define SERVER_LOG_ERROR(...)    SERVER_LOG(spdlog::level::err, __VA_ARGS__)
#define SERVER_LOG_CRITICAL(...) SERVER_LOG(spdlog::level::critical, __VA_ARGS__)

#endif // LOGGING_H_
