/**
 * @file      uci_engine.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief UciEngine class implementation.
 */

#include "uci/uci_engine.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <sstream>
#include <stdexcept>

namespace uci
{
    using namespace engine;
    using namespace std::chrono_literals;

    namespace
    {
        /**
         * @brief Split a line into words.
         */
        std::vector<std::string> split(std::string_view line)
        {
            std::vector<std::string> words;
            std::istringstream iss{std::string(line)};
            for (std::string word; iss >> word;)
            {
                words.push_back(word);
            }
            return words;
        }

        /**
         * @brief Parse an integer argument.
         */
        template <typename T>
        std::expected<T, std::string> parseNumber(const std::vector<std::string>& args, std::size_t index,
                                                  std::string_view name)
        {
            if (index >= args.size())
            {
                return std::unexpected(std::format("Missing value for {}", name));
            }

            T value{};
            const std::string& text = args[index];
            auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (ec != std::errc{} || end != text.data() + text.size())
            {
                return std::unexpected(std::format("Invalid value for {}: {}", name, text));
            }

            return value;
        }

        /**
         * @brief Parse a time argument, in milliseconds (some GUIs send negative times : they count as 0).
         */
        std::expected<std::chrono::milliseconds, std::string> parseTime(const std::vector<std::string>& args,
                                                                        std::size_t index, std::string_view name)
        {
            auto value = parseNumber<long long>(args, index, name);
            if (!value)
            {
                return std::unexpected(value.error());
            }
            return std::chrono::milliseconds{std::max(value.value(), 0LL)};
        }
    } // namespace

    std::expected<GoParams, std::string> parseGo(const std::vector<std::string>& args)
    {
        GoParams params;

        for (std::size_t i = 0; i < args.size(); i++)
        {
            const std::string& key = args[i];

            if (key == "infinite")
            {
                params.infinite = true;
                continue;
            }
            if (key == "ponder")
            {
                continue;
            }
            if (key == "searchmoves")
            {
                // Not supported : the moves listed after it are ignored
                break;
            }

            if (key == "wtime" || key == "btime" || key == "winc" || key == "binc" || key == "movetime")
            {
                auto time = parseTime(args, i + 1, key);
                if (!time)
                {
                    return std::unexpected(time.error());
                }

                if (key == "wtime")
                    params.time[core::Color::WHITE] = time.value();
                else if (key == "btime")
                    params.time[core::Color::BLACK] = time.value();
                else if (key == "winc")
                    params.increment[core::Color::WHITE] = time.value();
                else if (key == "binc")
                    params.increment[core::Color::BLACK] = time.value();
                else
                    params.moveTime = time.value();
            }
            else if (key == "movestogo" || key == "depth")
            {
                auto value = parseNumber<int>(args, i + 1, key);
                if (!value)
                {
                    return std::unexpected(value.error());
                }

                if (key == "movestogo")
                    params.movesToGo = value.value();
                else
                    params.depth = value.value();
            }
            else if (key == "nodes")
            {
                auto value = parseNumber<uint64_t>(args, i + 1, key);
                if (!value)
                {
                    return std::unexpected(value.error());
                }
                params.nodes = value.value();
            }
            else
            {
                return std::unexpected(std::format("Unknown go parameter: {}", key));
            }

            i++; // Skip the value
        }

        return params;
    }

    search::SearchLimits computeLimits(const GoParams& params, core::Color side) noexcept
    {
        search::SearchLimits limits;

        if (params.depth)
        {
            limits.depth = std::clamp(params.depth.value(), 1, search::MAX_DEPTH);
        }
        if (params.nodes)
        {
            limits.nodes = params.nodes.value();
        }
        if (params.infinite)
        {
            return limits;
        }

        if (params.moveTime)
        {
            limits.time = std::max(params.moveTime.value() - MOVE_OVERHEAD, std::chrono::milliseconds{1});
        }
        else if (params.time[side])
        {
            const std::chrono::milliseconds remaining = params.time[side].value();
            const int movesToGo = std::max(params.movesToGo.value_or(30), 1);

            const std::chrono::milliseconds target = remaining / movesToGo + params.increment[side] * 3 / 4;
            limits.time = std::max(std::min(target * 3, remaining - MOVE_OVERHEAD), std::chrono::milliseconds{1});
            limits.softTime = std::min(target, limits.time);
        }

        return limits;
    }

    std::expected<game::Game, std::string> parsePosition(const std::vector<std::string>& args)
    {
        if (args.empty())
        {
            return std::unexpected("Missing position: startpos or fen <fen>");
        }

        std::size_t i = 0;
        std::string fen;

        if (args[0] == "startpos")
        {
            fen = std::string(core::START_FEN);
            i = 1;
        }
        else if (args[0] == "fen")
        {
            std::vector<std::string> fields;
            for (i = 1; i < args.size() && args[i] != "moves"; i++)
            {
                fields.push_back(args[i]);
            }

            // Some GUIs leave the move counters out
            if (fields.size() == 4)
            {
                fields.insert(fields.end(), {"0", "1"});
            }
            if (fields.size() != 6)
            {
                return std::unexpected("Invalid FEN: expected 6 fields");
            }

            for (const std::string& field : fields)
            {
                fen += (fen.empty() ? "" : " ") + field;
            }
        }
        else
        {
            return std::unexpected(std::format("Invalid position: {}", args[0]));
        }

        std::optional<game::Game> game;
        try
        {
            game.emplace(fen);
        }
        catch (const std::invalid_argument& e)
        {
            return std::unexpected(std::format("Invalid FEN: {}", e.what()));
        }

        if (i < args.size())
        {
            if (args[i] != "moves")
            {
                return std::unexpected(std::format("Expected \"moves\", got: {}", args[i]));
            }

            for (i++; i < args.size(); i++)
            {
                std::expected<void, std::string> played = game->playUciMove(args[i]);
                if (!played)
                {
                    return std::unexpected(std::format("Invalid move {}: {}", args[i], played.error()));
                }
            }
        }

        return std::move(game.value());
    }

    std::string formatInfo(const search::SearchResult& result)
    {
        std::string score;
        if (result.score >= search::MATE_BOUND)
        {
            score = std::format("mate {}", (search::MATE - result.score + 1) / 2);
        }
        else if (result.score <= -search::MATE_BOUND)
        {
            score = std::format("mate -{}", (search::MATE + result.score) / 2);
        }
        else
        {
            score = std::format("cp {}", result.score);
        }

        const long long time = result.elapsed.count();
        const uint64_t nps = result.nodes * 1000 / static_cast<uint64_t>(std::max(time, 1LL));

        std::string info =
            std::format("info depth {} score {} nodes {} nps {} time {}", result.depth, score, result.nodes, nps, time);
        if (!result.pv.empty())
        {
            info += " pv";
            for (const game::Move& move : result.pv)
            {
                info += " " + move.toUci();
            }
        }

        return info;
    }

    UciEngine::UciEngine(std::ostream& out)
        : m_out(out)
        , m_searcher(std::make_unique<search::Searcher>(DEFAULT_HASH_MB))
    {
    }

    UciEngine::~UciEngine() noexcept
    {
        this->stop();
        this->wait();
    }

    void UciEngine::run(std::istream& in)
    {
        for (std::string line; std::getline(in, line);)
        {
            if (!this->handle(line))
            {
                return;
            }
        }

        // End of the input : same as "quit"
        this->handle("quit");
    }

    bool UciEngine::handle(std::string_view line)
    {
        std::vector<std::string> words = split(line);
        if (words.empty())
        {
            return true;
        }

        const std::string command = words[0];
        const std::vector<std::string> args(words.begin() + 1, words.end());

        if (command == "uci")
        {
            this->uci();
        }
        else if (command == "isready")
        {
            this->send("readyok");
        }
        else if (command == "ucinewgame")
        {
            this->stop();
            this->wait();
            m_searcher->clear();
        }
        else if (command == "setoption")
        {
            this->setOption(args);
        }
        else if (command == "position")
        {
            this->position(args);
        }
        else if (command == "go")
        {
            this->go(args);
        }
        else if (command == "stop")
        {
            this->stop();
        }
        else if (command == "quit")
        {
            this->stop();
            this->wait();
            return false;
        }
        else if (command == "d")
        {
            // Not UCI : print the current position, for debugging
            this->send(std::format("info string fen {}", m_game.toFen()));
        }
        else
        {
            this->send(std::format("info string Unknown command: {}", command));
        }

        return true;
    }

    void UciEngine::wait() noexcept
    {
        if (m_searchThread.joinable())
        {
            m_searchThread.join();
        }
    }

    void UciEngine::uci()
    {
        this->send(std::format("id name {} {}", ENGINE_NAME, ENGINE_VERSION));
        this->send(std::format("id author {}", ENGINE_AUTHOR));
        this->send(std::format("option name Hash type spin default {} min 1 max {}", DEFAULT_HASH_MB, MAX_HASH_MB));
        this->send("option name Level type combo default none var none var easy var medium var hard var max");
        this->send("uciok");
    }

    void UciEngine::setOption(const std::vector<std::string>& args)
    {
        // setoption name <name> value <value>
        if (args.size() == 4 && args[0] == "name" && args[1] == "Hash" && args[2] == "value")
        {
            auto size = parseNumber<std::size_t>(args, 3, "Hash");
            if (!size)
            {
                this->send(std::format("info string {}", size.error()));
                return;
            }

            this->stop();
            this->wait();
            m_hashMb = std::clamp<std::size_t>(size.value(), 1, MAX_HASH_MB);
            m_searcher = std::make_unique<search::Searcher>(m_hashMb);
            return;
        }

        if (args.size() == 4 && args[0] == "name" && args[1] == "Level" && args[2] == "value")
        {
            std::optional<search::EngineLevel> level = search::parseEngineLevel(args[3]);
            if (!level && args[3] != "none")
            {
                this->send(std::format("info string Invalid level: {}", args[3]));
                return;
            }

            this->stop();
            this->wait();
            m_level = level;
            return;
        }

        this->send("info string Unsupported option");
    }

    void UciEngine::position(const std::vector<std::string>& args)
    {
        std::expected<game::Game, std::string> game = parsePosition(args);
        if (!game)
        {
            this->send(std::format("info string {}", game.error()));
            return;
        }

        m_game = std::move(game.value());
    }

    void UciEngine::go(const std::vector<std::string>& args)
    {
        if (m_searching.load())
        {
            this->send("info string A search is already running");
            return;
        }

        // The previous search is over : release its thread
        this->wait();

        std::expected<GoParams, std::string> params = parseGo(args);
        if (!params)
        {
            this->send(std::format("info string {}", params.error()));
            return;
        }

        search::SearchLimits limits = computeLimits(params.value(), m_game.m_state.m_sideToMove);
        const bool infinite = params->infinite;

        // Reset before the search starts : a "stop" sent right after "go" isn't lost
        m_stopFlag.store(false);
        limits.stop = &m_stopFlag;
        m_searching.store(true);

        m_searchThread = std::thread([this, game = m_game, limits, infinite]() {
            search::SearchResult result;
            if (m_level)
            {
                // shortcut: the level's own limits, the clock is ignored : give it a clock longer than 1.5 s a move
                result.bestMove = search::chooseEngineMove(*m_searcher, game, m_level.value(), m_random, &m_stopFlag);
            }
            else
            {
                result = m_searcher->search(game, limits,
                                            [this](const search::SearchResult& info) { this->send(formatInfo(info)); });
            }

            // "go infinite" : the best move waits for "stop"
            if (infinite)
            {
                std::unique_lock lock(m_stopMutex);
                m_stopCondition.wait(lock, [this] { return m_stopFlag.load(); });
            }

            this->send(std::format("bestmove {}", result.bestMove ? result.bestMove->toUci() : "0000"));
            m_searching.store(false);
        });
    }

    void UciEngine::stop() noexcept
    {
        {
            std::lock_guard lock(m_stopMutex);
            m_stopFlag.store(true);
        }
        m_stopCondition.notify_all();
    }

    void UciEngine::send(std::string_view line)
    {
        std::lock_guard lock(m_outMutex);
        m_out << line << '\n' << std::flush;
    }

} // namespace uci
