/**
 * @file      uci_engine.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief UCI protocol : lets chess GUIs and tools (cutechess-cli, fastchess, Arena...) use the engine.
 */

#ifndef UCI_ENGINE_H_
#define UCI_ENGINE_H_

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <expected>
#include <istream>
#include <memory>
#include <mutex>
#include <optional>
#include <ostream>
#include <random>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "engine/game/game.h"
#include "engine/search/engine_player.h"
#include "engine/search/search.h"

#ifndef PROJECT_VERSION
#define PROJECT_VERSION "unknown"
#endif

namespace uci
{
    inline constexpr std::string_view ENGINE_NAME = "Better Chess Engine";
    inline constexpr std::string_view ENGINE_VERSION = PROJECT_VERSION; // The project's version (meson.build)
    inline constexpr std::string_view ENGINE_AUTHOR = "Thibault Thomas";

    inline constexpr std::size_t DEFAULT_HASH_MB = 16; // Transposition table size
    inline constexpr std::size_t MAX_HASH_MB = 1024;

    // Time kept aside for each move, for the communication with the GUI
    inline constexpr std::chrono::milliseconds MOVE_OVERHEAD{30};

    /**
     * @struct GoParams
     * @brief Parameters of a "go" command.
     */
    struct GoParams
    {
        std::optional<std::chrono::milliseconds> time[engine::core::Color::N_COLORS]; // wtime / btime
        std::chrono::milliseconds increment[engine::core::Color::N_COLORS]{};         // winc / binc
        std::optional<int> movesToGo;                                                 // movestogo
        std::optional<std::chrono::milliseconds> moveTime;                            // movetime
        std::optional<int> depth;                                                     // depth
        std::optional<uint64_t> nodes;                                                // nodes
        bool infinite = false;                                                        // infinite (until "stop")
    };

    /**
     * @brief Parse the arguments of a "go" command.
     *
     * @param [in] args : the words after "go"
     * @return the parameters / error message
     */
    std::expected<GoParams, std::string> parseGo(const std::vector<std::string>& args);

    /**
     * @brief Compute the search limits of a "go" command, for the side to move.
     *
     * @details
     * movetime : that time (minus the move overhead). Otherwise, with a clock : a target time (soft
     * limit) of the remaining time divided by the number of moves to go (30 if unknown), plus 3/4 of
     * the increment, and a maximum time (hard limit) of 3 times that, never more than the remaining
     * time minus the move overhead. depth and nodes limit the search too.
     *
     * @param [in] params : the "go" parameters
     * @param [in] side   : the side to move
     * @return engine::search::SearchLimits : the limits
     */
    engine::search::SearchLimits computeLimits(const GoParams& params, engine::core::Color side) noexcept;

    /**
     * @brief Parse a "position" command into a game.
     *
     * @param [in] args : the words after "position" ("startpos" | "fen <6 fields>", then "moves ...")
     * @return the game / error message
     */
    std::expected<engine::game::Game, std::string> parsePosition(const std::vector<std::string>& args);

    /**
     * @brief Format a search result as an "info" line.
     *
     * @param [in] result : the search result (of a completed depth)
     * @return std::string : "info depth ... score cp|mate ... nodes ... nps ... time ... pv ..."
     */
    std::string formatInfo(const engine::search::SearchResult& result);

    /**
     * @class UciEngine
     * @brief Answers the UCI commands read from a stream, on another stream.
     *
     * @details
     * Searches run on their own thread, so that "stop", "isready" and "quit" are answered during a search.
     * The output is protected by a mutex : the search thread writes "info" and "bestmove" lines.
     */
    class UciEngine
    {
      public:
        /**
         * @brief Constructor.
         *
         * @param [out] out : where to write the answers
         */
        explicit UciEngine(std::ostream& out);

        /**
         * @brief Destructor : stops and waits for the running search.
         */
        ~UciEngine() noexcept;

        UciEngine(const UciEngine&) = delete;
        UciEngine& operator=(const UciEngine&) = delete;

        /**
         * @brief Read and handle commands until "quit" or the end of the input.
         *
         * @param [in] in : where to read the commands
         */
        void run(std::istream& in);

        /**
         * @brief Handle one command.
         *
         * @param [in] line : the command
         * @return bool : false after "quit"
         */
        bool handle(std::string_view line);

        /**
         * @brief Wait for the running search to finish (if any).
         */
        void wait() noexcept;

      private:
        void uci();
        void setOption(const std::vector<std::string>& args);
        void position(const std::vector<std::string>& args);
        void go(const std::vector<std::string>& args);
        void stop() noexcept;

        /**
         * @brief Write a line on the output (thread-safe).
         */
        void send(std::string_view line);

        std::ostream& m_out;                                  // Answers
        std::mutex m_outMutex;                                // Protects m_out
        engine::game::Game m_game;                            // Current position
        std::size_t m_hashMb = DEFAULT_HASH_MB;               // Transposition table size
        std::unique_ptr<engine::search::Searcher> m_searcher; // Searcher (owns the transposition table)
        std::thread m_searchThread;                           // Last search's thread (joined before the next one)
        std::atomic<bool> m_searching = false;                // A search is running (until its best move is sent)
        std::optional<engine::search::EngineLevel> m_level;   // Plays like the website's level (none : full strength)
        std::mt19937 m_random{std::random_device{}()};        // Random moves of the weaker levels

        // Set by "stop" / "quit" : stops the search, and lets "go infinite" send its best move
        std::atomic<bool> m_stopFlag = false;
        std::mutex m_stopMutex;
        std::condition_variable m_stopCondition;
    };

} // namespace uci

#endif // UCI_ENGINE_H_
