/**
 * @file      options.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Options handling logic (single-mode build).
 */
#ifndef OPTIONS_H_
#define OPTIONS_H_

#include <charconv>
#include <cstdint>
#include <expected>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include "engine/benchmark/benchmark.h"
#include "engine/core/enums.h"
#include "engine/search/engine_player.h"

// clang-format off
namespace options
{
    /**
     * @enum  Benchmark
     * @brief The performance benchmarks.
     */
    enum class Benchmark
    {
        PERFT,  // Move generation
        SEARCH, // Search at a fixed depth
    };

    inline const std::string BENCH_USAGE = "Usage : ./chess --bench perft <depth> (1 <= depth <= 10) | "
                                           "--bench search [<depth>] (1 <= depth <= 20, default 7)";

    struct Options
    {
        std::optional<std::string> fen{};
        std::optional<engine::core::Color> color{};          // Player's color against the engine (asked if not set)
        std::optional<engine::search::EngineLevel> level{}; // Engine's level (asked if not set)
        bool pvp{false};                                    // Two players on the same console, no engine
        std::optional<Benchmark> benchmark{};
        int benchmark_depth{0};
        bool server{false};
        std::string address{"127.0.0.1"};
        uint16_t port{8080};
        std::optional<std::string> connect{};
        std::optional<std::string> name{};
        std::optional<std::string> token{};
    };

    /**
     * @brief Parse the --port argument.
     *
     * @param [in] portStr : the port as entered by the user
     * @return uint16_t : the port, or an error message if not an integer in [1, 65535]
     */
    inline std::expected<uint16_t, std::string> parsePort(const std::string& portStr)
    {
        int port = 0;
        auto [end, ec] = std::from_chars(portStr.data(), portStr.data() + portStr.size(), port);

        if (ec != std::errc{} || end != portStr.data() + portStr.size() || port < 1 || port > 65535)
        {
            return std::unexpected("Invalid port: expected an integer in [1, 65535]");
        }

        return static_cast<uint16_t>(port);
    }

    /**
     * @brief Parse the benchmark options : --bench perft <depth> or --bench search [<depth>].
     *
     * @param [in]      args : the command-line arguments, starting with --bench
     * @param [in, out] opt  : the options to fill
     * @return nothing / error message if the benchmark or its depth is invalid
     */
    inline std::expected<void, std::string> parseBenchOptions(const std::vector<std::string>& args, Options& opt)
    {
        if (args.size() < 2 || args.size() > 3 || args[0] != "--bench")
        {
            return std::unexpected(BENCH_USAGE);
        }

        int maxDepth = 0;
        if (args[1] == "perft" && args.size() == 3)
        {
            opt.benchmark = Benchmark::PERFT;
            maxDepth = engine::benchmark::MAX_PERFT_DEPTH;
        }
        else if (args[1] == "search")
        {
            opt.benchmark = Benchmark::SEARCH;
            maxDepth = engine::benchmark::MAX_SEARCH_DEPTH;
            opt.benchmark_depth = engine::benchmark::DEFAULT_SEARCH_DEPTH;
        }
        else
        {
            return std::unexpected(BENCH_USAGE);
        }

        if (args.size() == 3)
        {
            const std::string& depthStr = args[2];
            int depth = 0;
            auto [end, ec] = std::from_chars(depthStr.data(), depthStr.data() + depthStr.size(), depth);

            if (ec != std::errc{} || end != depthStr.data() + depthStr.size() || depth < 1 || depth > maxDepth)
            {
                opt.benchmark.reset();
                return std::unexpected(BENCH_USAGE);
            }

            opt.benchmark_depth = depth;
        }

        return std::expected<void, std::string>{};
    }

    /**
     * @brief Parse the options of a game in the console, in any order :
     * [--fen <fen>] [--white | --black | --random] [--easy | --medium | --hard | --max], or [--fen <fen>] --pvp.
     * --random picks the player's color now.
     *
     * @param [in]      args  : the command-line arguments
     * @param [in, out] opt   : the options to fill
     * @param [in]      usage : the error message for an unknown option
     * @return nothing / error message if an option is invalid, repeated or conflicting
     */
    inline std::expected<void, std::string> parseGameOptions(const std::vector<std::string>& args, Options& opt,
                                                             const std::string& usage)
    {
        bool colorGiven = false;

        for (std::size_t i = 0; i < args.size(); i++)
        {
            const std::string& arg = args[i];

            if (arg == "--fen")
            {
                if (i + 1 >= args.size())
                {
                    return std::unexpected(usage);
                }

                if (opt.fen.has_value())
                {
                    return std::unexpected("Give one FEN only");
                }

                opt.fen = args[++i];
            }
            else if (arg == "--white" || arg == "--black" || arg == "--random")
            {
                if (colorGiven)
                {
                    return std::unexpected("Choose one color : --white, --black or --random");
                }

                colorGiven = true;

                if (arg == "--random")
                {
                    std::random_device device;
                    opt.color = std::bernoulli_distribution(0.5)(device) ? engine::core::Color::WHITE
                                                                          : engine::core::Color::BLACK;
                }
                else
                {
                    opt.color = arg == "--white" ? engine::core::Color::WHITE : engine::core::Color::BLACK;
                }
            }
            else if (arg.starts_with("--") && engine::search::parseEngineLevel(arg.substr(2)).has_value())
            {
                if (opt.level.has_value())
                {
                    return std::unexpected("Choose one level : --easy, --medium, --hard or --max");
                }

                opt.level = engine::search::parseEngineLevel(arg.substr(2));
            }
            else if (arg == "--pvp")
            {
                opt.pvp = true;
            }
            else
            {
                return std::unexpected(usage);
            }
        }

        if (opt.pvp && (colorGiven || opt.level.has_value()))
        {
            return std::unexpected("--pvp is a game between two players : it takes no color nor level");
        }

        return std::expected<void, std::string>{};
    }

    /**
     * @brief Parse the server's options : pairs of --address <ip> / --port <port>.
     *
     * @param [in]      args  : the command-line arguments
     * @param [in]      first : index of the first server option in args
     * @param [in, out] opt   : the options to fill
     * @param [in]      usage : the error message for an unknown option
     * @return nothing / error message if an option is invalid
     */
    inline std::expected<void, std::string> parseServerOptions(const std::vector<std::string>& args,
                                                               std::size_t first, Options& opt,
                                                               const std::string& usage)
    {
        for (std::size_t i = first; i < args.size(); i += 2)
        {
            if (i + 1 >= args.size())
            {
                return std::unexpected(usage);
            }

            if (args[i] == "--address")
            {
                opt.address = args[i + 1];
            }
            else if (args[i] == "--port")
            {
                auto port = parsePort(args[i + 1]);
                if (!port)
                {
                    return std::unexpected(port.error());
                }

                opt.port = port.value();
            }
            else
            {
                return std::unexpected(usage);
            }
        }

        opt.server = true;
        return std::expected<void, std::string>{};
    }

    /**
     * @brief Parse the online console options : --connect <url>, then pairs of --name <name> / --token <token>.
     *
     * @param [in]      args  : the command-line arguments, starting with --connect
     * @param [in, out] opt   : the options to fill
     * @param [in]      usage : the error message for an unknown option
     * @return nothing / error message if an option is invalid
     */
    inline std::expected<void, std::string> parseConnectOptions(const std::vector<std::string>& args, Options& opt,
                                                                const std::string& usage)
    {
        if (args.size() < 2 || args.size() % 2 != 0)
        {
            return std::unexpected(usage);
        }

        opt.connect = args[1];

        for (std::size_t i = 2; i < args.size(); i += 2)
        {
            if (args[i] == "--name")
            {
                opt.name = args[i + 1];
            }
            else if (args[i] == "--token")
            {
                opt.token = args[i + 1];
            }
            else
            {
                return std::unexpected(usage);
            }
        }

        return std::expected<void, std::string>{};
    }

    /**
     * @brief Validate argv and return Options or an error message.
     *
     * - generate_magics builds take no option.
     * - Every other build accepts --bench perft <depth> and --bench search [<depth>].
     * - Console builds start a game against the engine : [--fen <fen>] [--white | --black | --random]
     *   [--easy | --medium | --hard | --max] (what is not given is asked), or between two players : [--fen <fen>] --pvp.
     * - Server builds also accept [--server] [--address <ip>] [--port <port>], and start the server.
     * - Console + server builds start a game by default (same options as console builds), the server with
     *   --server [--address <ip>] [--port <port>], or an online game in the console with
     *   --connect <url> [--name <name>] [--token <token>].
     * - UCI builds take no other option : they speak UCI on stdin / stdout.
     */
    inline std::expected<Options, std::string> parse(int argc, char* argv[])
    {
        std::vector<std::string> args{argv + 1, argv + argc};
        Options opt;

        #if defined(GENERATE_MAGICS)
            if (!args.empty())
            {
                return std::unexpected("This build takes no command-line options");
            }
            return opt;
        #else
            // --bench perft <depth> | --bench search [<depth>]
            if (!args.empty() && args[0] == "--bench")
            {
                auto parsed = parseBenchOptions(args, opt);
                if (!parsed)
                {
                    return std::unexpected(parsed.error());
                }

                return opt;
            }

            #if defined(RUN_SERVER) && defined(PLAY_CONSOLE)
                const std::string usage = "Usage : ./chess [--fen <fen>] [--white | --black | --random] "
                                          "[--easy | --medium | --hard | --max] | [--fen <fen>] --pvp | "
                                          "--server [--address <ip>] [--port <port>] | "
                                          "--connect <url> [--name <name>] [--token <token>] | --bench perft <depth> | --bench search [<depth>]";

                // --connect <url> [--name <name>] [--token <token>]
                if (args[0] == "--connect")
                {
                    auto parsed = parseConnectOptions(args, opt, usage);
                    if (!parsed)
                    {
                        return std::unexpected(parsed.error());
                    }

                    return opt;
                }

                // --server [--address <ip>] [--port <port>]
                if (args[0] == "--server")
                {
                    auto parsed = parseServerOptions(args, 1, opt, usage);
                    if (!parsed)
                    {
                        return std::unexpected(parsed.error());
                    }

                    return opt;
                }

                // A game in the console
                auto parsed = parseGameOptions(args, opt, usage);
                if (!parsed)
                {
                    return std::unexpected(parsed.error());
                }

                return opt;
            #elif defined(RUN_UCI)
                if (!args.empty())
                {
                    return std::unexpected("Usage : ./chess [--bench perft <depth> | --bench search [<depth>]] (speaks UCI on stdin / stdout)");
                }
                return opt;
            #elif defined(RUN_SERVER)
                const std::string usage = "Usage : ./chess [--server] [--address <ip>] [--port <port>] | --bench perft <depth> | --bench search [<depth>]";

                // --server is optional : this build only runs the server
                auto parsed = parseServerOptions(args, (!args.empty() && args[0] == "--server") ? 1 : 0, opt, usage);
                if (!parsed)
                {
                    return std::unexpected(parsed.error());
                }

                return opt;
            #elif defined(PLAY_CONSOLE)
                const std::string usage = "Usage : ./chess [--fen <fen>] [--white | --black | --random] "
                                          "[--easy | --medium | --hard | --max] | [--fen <fen>] --pvp | --bench perft <depth> | --bench search [<depth>]";

                auto parsed = parseGameOptions(args, opt, usage);
                if (!parsed)
                {
                    return std::unexpected(parsed.error());
                }

                return opt;
            #else
                return std::unexpected(
                    "Usage : ./chess --bench perft <depth> | --bench search [<depth>] (build with -Dconsole=true, -Dserver=true or -Duci=true to play)");
            #endif
        #endif
    }

} // namespace options

#endif // OPTIONS_H_
