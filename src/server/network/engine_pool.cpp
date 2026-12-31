/**
 * @file      engine_pool.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief EnginePool class implementation.
 */

#include "server/network/engine_pool.h"

#include <algorithm>
#include <chrono>
#include <memory>
#include <random>

#include "logging/logging.h"
#include "server/core/engine_player.h"

namespace server::network
{
    EnginePool::EnginePool(boost::asio::io_context& ioc, std::size_t threads, ResultHandler onResult)
        : m_ioc(ioc)
        , m_onResult(std::move(onResult))
    {
        if (threads == 0)
        {
            const std::size_t cores = std::thread::hardware_concurrency();
            threads = cores > 1 ? cores - 1 : 1;
        }
        threads = std::clamp<std::size_t>(threads, 1, MAX_THREADS);

        for (std::size_t i = 0; i < threads; i++)
        {
            m_threads.emplace_back(&EnginePool::work, this);
        }

        SERVER_LOG_INFO("Engine pool started with {} threads", threads);
    }

    EnginePool::~EnginePool() noexcept
    {
        {
            std::lock_guard lock(m_mutex);
            m_stopping = true;
        }
        m_stop.store(true);
        m_condition.notify_all();

        for (std::thread& thread : m_threads)
        {
            thread.join();
        }
    }

    void EnginePool::submit(core::EngineRequest&& request)
    {
        {
            std::lock_guard lock(m_mutex);
            m_queue.push_back(std::move(request));
        }
        m_condition.notify_one();
    }

    void EnginePool::work()
    {
        engine::search::Searcher searcher(HASH_MB);
        std::mt19937 random(std::random_device{}());

        while (true)
        {
            std::optional<core::EngineRequest> request;
            {
                std::unique_lock lock(m_mutex);
                m_condition.wait(lock, [this] { return m_stopping || !m_queue.empty(); });

                if (m_stopping)
                {
                    return;
                }

                request.emplace(std::move(m_queue.front()));
                m_queue.pop_front();
            }

            const auto start = std::chrono::steady_clock::now();
            std::optional<engine::game::Move> move =
                core::chooseEngineMove(searcher, request->game, request->level, random, &m_stop, request->budget);
            const auto elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);

            std::optional<std::string> uci;
            if (move.has_value())
            {
                uci = move->toUci();
            }

            SERVER_LOG_DEBUG("Room {}: engine found {} in {} ms", request->code, uci.value_or("no move"),
                             elapsed.count());

            // The weaker levels don't answer at once : the rest of their thinking delay, on a timer
            const std::chrono::milliseconds wait =
                engine::search::thinkingDelay(request->level, request->game.m_moveList.size(), request->budget,
                                              random) -
                elapsed;

            boost::asio::post(m_ioc, [this, wait, code = request->code, id = request->id, uci = std::move(uci)]() {
                if (wait.count() <= 0)
                {
                    m_onResult(code, id, uci);
                    return;
                }

                auto timer = std::make_shared<boost::asio::steady_timer>(m_ioc, wait);
                timer->async_wait([this, timer, code, id, uci](boost::system::error_code ec) {
                    if (!ec)
                    {
                        m_onResult(code, id, uci);
                    }
                });
            });
        }
    }

} // namespace server::network
