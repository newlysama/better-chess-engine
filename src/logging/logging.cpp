/**
 * @file      logging.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Logging system implementation.
 */

#include "logging/logging.h"

#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <vector>

#include "conf/paths.h"

namespace logging
{
#if defined(BUILD_RELEASE)
    bool isRelease = true;
    bool isTest = false;
#elif defined(BUILD_TEST)
    bool isTest = true;
    bool isRelease = false;
#else
    bool isRelease = false;
    bool isTest = false;
#endif

    // Loggers
    static std::shared_ptr<spdlog::logger> logger;
    static std::shared_ptr<spdlog::logger> serverLogger;

    // Server log files rotation : 5 files of 10 MiB
    static constexpr std::size_t SERVER_LOG_FILE_SIZE = 10 * 1024 * 1024;
    static constexpr std::size_t SERVER_LOG_FILES = 5;

    void init_logger()
    {
        if (logger)
            return;

        // Create empty sink_ptr
        spdlog::sink_ptr sink;

        // Fill sink depending on the build mode
        if (isRelease || isTest)
        {
            sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(conf::paths::logFilePath, true);
        }

        else
        {
            sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        }

        // Create and configure logger
        logger = std::make_shared<spdlog::logger>("engine", std::initializer_list<spdlog::sink_ptr>{sink});
        logger->set_level(isRelease ? spdlog::level::info : spdlog::level::trace);
        logger->flush_on(spdlog::level::info);
        spdlog::register_logger(logger);
    }

    std::shared_ptr<spdlog::logger> get_logger()
    {
        init_logger();
        return logger;
    }

    void init_server_logger()
    {
        if (serverLogger)
            return;

        std::vector<spdlog::sink_ptr> sinks;

        // Release / test : rotating files, appended across restarts
        if (isRelease || isTest)
        {
            sinks.push_back(std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                conf::paths::serverLogFilePath, SERVER_LOG_FILE_SIZE, SERVER_LOG_FILES));
        }

        // Release / debug / profile : stdout (read by Docker, systemd, etc...)
        if (!isTest)
        {
            sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
        }

        // Create and configure logger
        serverLogger = std::make_shared<spdlog::logger>("server", sinks.begin(), sinks.end());
        serverLogger->set_level(isRelease ? spdlog::level::info : spdlog::level::trace);
        serverLogger->flush_on(spdlog::level::info);
        spdlog::register_logger(serverLogger);
    }

    std::shared_ptr<spdlog::logger> get_server_logger()
    {
        init_server_logger();
        return serverLogger;
    }
} // namespace logging
