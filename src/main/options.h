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
#include <string>
#include <string_view>
#include <vector>

// clang-format off
namespace options
{
    struct Options
    {
        std::optional<std::string> fen{};
        bool benchmark{false};
        int benchmark_depth{0};
        std::string address{"127.0.0.1"};
        uint16_t port{8080};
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
     * @brief Parse the --bench depth argument.
     *
     * @param [in] depthStr : the depth as entered by the user
     * @return int : the depth, or an error message if not an integer in [1, 10]
     */
    inline std::expected<int, std::string> parseBenchDepth(const std::string& depthStr)
    {
        int depth = 0;
        auto [end, ec] = std::from_chars(depthStr.data(), depthStr.data() + depthStr.size(), depth);

        if (ec != std::errc{} || end != depthStr.data() + depthStr.size() || depth < 1 || depth > 10)
        {
            return std::unexpected("Usage : ./chess --bench <depth> (1 <= depth <= 10)");
        }

        return depth;
    }

    /**
     * @brief Validate argv and return Options or an error message.
     *
     * - generate_magics builds take no option.
     * - Every other build accepts --bench <depth>.
     * - Console builds also accept --fen <fen>, and start a game when no option is given.
     * - Server builds also accept --address <ip> and --port <port>, and start the server.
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
            // --bench <depth>
            if (args.size() == 2 && args[0] == "--bench")
            {
                auto depth = parseBenchDepth(args[1]);
                if (!depth)
                {
                    return std::unexpected(depth.error());
                }

                opt.benchmark = true;
                opt.benchmark_depth = depth.value();
                return opt;
            }

            #if defined(RUN_SERVER)
                const std::string usage = "Usage : ./chess [--address <ip>] [--port <port>] | --bench <depth>";

                for (std::size_t i = 0; i < args.size(); i += 2)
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

                return opt;
            #elif defined(PLAY_CONSOLE)
                if (args.empty())
                    return opt;

                // --fen <FEN>
                if (args.size() == 2 && args[0] == "--fen")
                {
                    opt.fen = std::string(args[1]);
                    return opt;
                }

                return std::unexpected("Usage : ./chess [--fen <fen> | --bench <depth>]");
            #else
                return std::unexpected("Usage : ./chess --bench <depth> (build with -Dconsole=true or -Dserver=true to play)");
            #endif
        #endif
    }

} // namespace options

#endif // OPTIONS_H_
