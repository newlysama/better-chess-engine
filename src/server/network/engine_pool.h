/**
 * @file      engine_pool.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Threads searching the engine's moves, away from the network thread.
 */

#ifndef ENGINE_POOL_H_
#define ENGINE_POOL_H_

#include <atomic>
#include <boost/asio.hpp>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "server/core/lobby.h"

namespace server::network
{
    /**
     * @class EnginePool
     * @brief A fixed number of threads, each with its own searcher, searching the engine's moves.
     *
     * @details
     * Requests are queued, and searched in order. Each result is posted to the io_context, so the
     * handler runs on the network thread, like everything touching the lobby. The number of requests
     * is bounded by the lobby (one per running game against the engine, MAX_ENGINE_GAMES at most).
     */
    class EnginePool
    {
      public:
        static constexpr std::size_t MAX_THREADS = 8; // Threads at most, whatever the number of cores
        static constexpr std::size_t HASH_MB = 16;    // Transposition table of each thread

        // Called on the network thread with the room's code, the request's id and the move found
        using ResultHandler = std::function<void(const std::string&, std::uint64_t, std::optional<std::string>)>;

        /**
         * @brief Constructor : starts the threads.
         *
         * @param [in] ioc      : the network thread's io_context, where the results are posted
         * @param [in] threads  : number of threads (0 : one per core but one, between 1 and MAX_THREADS)
         * @param [in] onResult : called with each result, on the network thread
         */
        EnginePool(boost::asio::io_context& ioc, std::size_t threads, ResultHandler onResult);

        /**
         * @brief Destructor : stops the running searches and joins the threads.
         */
        ~EnginePool() noexcept;

        EnginePool(const EnginePool&) = delete;
        EnginePool& operator=(const EnginePool&) = delete;

        /**
         * @brief Queue a request.
         */
        void submit(core::EngineRequest&& request);

        /**
         * @brief Get the number of threads.
         */
        inline std::size_t getThreadsCount() const noexcept
        {
            return m_threads.size();
        }

      private:
        /**
         * @brief A thread's loop : search the queued requests until the pool stops.
         */
        void work();

        boost::asio::io_context& m_ioc;          // Network thread's io_context
        ResultHandler m_onResult;                // Results handler
        std::mutex m_mutex;                      // Protects the queue and m_stopping
        std::condition_variable m_condition;     // Signals new requests and the stop
        std::deque<core::EngineRequest> m_queue; // Requests to search
        bool m_stopping = false;                 // The pool is stopping
        std::atomic<bool> m_stop = false;        // Stops the running searches
        std::vector<std::thread> m_threads;      // Threads
    };

} // namespace server::network

#endif // ENGINE_POOL_H_
