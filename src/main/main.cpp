/**
 * @file      main.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Entry point of the program
 */

#include <cstdlib>
#include <print>
#include <stdexcept>

#include "engine/benchmark/benchmark.h"
#include "engine/magics_generator/magics_generator.h"
#include "logging/logging.h"
#include "main/console_runner/console_runner.h"
#include "main/options.h"

#if defined(RUN_SERVER)
#include "main/server_runner/server_runner.h"
#endif

#if defined(RUN_SERVER) && defined(PLAY_CONSOLE)
#include "main/online_runner/online_runner.h"
#endif

#if defined(RUN_UCI)
#include <iostream>

#include "uci/uci_engine.h"
#endif

/**
 * @brief Run the program according to the defined options
 *
 * @param [in] options : processed user entered options
 */

static int run([[maybe_unused]] const options::Options& options)
{
#if defined(GENERATE_MAGICS)
    engine::magics_generator::initMagics();
    return 0;

#else
    if (options.benchmark == options::Benchmark::PERFT)
    {
        engine::benchmark::runPerftBenchmark(options.benchmark_depth);
        return 0;
    }

    if (options.benchmark == options::Benchmark::SEARCH)
    {
        engine::benchmark::runSearchBenchmark(options.benchmark_depth);
        return 0;
    }

#if defined(RUN_UCI)
// stdout belongs to the protocol : no engine logs there (debug / profile builds log to the console)
#if !defined(BUILD_RELEASE)
    logging::get_logger()->set_level(spdlog::level::off);
#endif

    uci::UciEngine engine{std::cout};
    engine.run(std::cin);
    return 0;
#endif

#if defined(RUN_SERVER)
    if (options.server)
    {
        server_runner::ServerRunner runner{options.address, options.port};
        return runner.run();
    }
#endif

#if defined(RUN_SERVER) && defined(PLAY_CONSOLE)
    if (options.connect.has_value())
    {
        online_runner::OnlineRunner runner{options.connect.value(), options.name, options.token};
        return runner.run();
    }
#endif

#if defined(PLAY_CONSOLE)
    auto fen = options.fen;

    try
    {
        console_runner::ConsoleRunner runner =
            fen.has_value() ? console_runner::ConsoleRunner{fen.value()} : console_runner::ConsoleRunner{};

        if (options.pvp)
        {
            runner.runGame();
        }
        else
        {
            runner.runEngineGame(options.color, options.level);
        }
    }
    catch (const std::invalid_argument& e)
    {
        std::println("Invalid FEN: {}", e.what());
        return EXIT_FAILURE;
    }
#endif

    return 0;
#endif
}

int main(int argc, char* argv[])
{
    // Logger
    logging::init_logger();

    // Argument parsing
    auto parsed = options::parse(argc, argv);

    if (!parsed)
    {
        std::println("Argument error: {}", parsed.error());
        return EXIT_FAILURE;
    }

    // Dispatch according to mode
    const auto& options = parsed.value();
    return run(options);
}
