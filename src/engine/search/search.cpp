/**
 * @file      search.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Searcher class implementation.
 */

#include "engine/search/search.h"

#include <algorithm>
#include <utility>

#include "engine/search/evaluation.h"

namespace engine::search
{
    using namespace engine::core;
    using namespace engine::game;

    namespace
    {
        // Move ordering scores : the higher, the sooner the move is searched
        constexpr int TT_MOVE_SCORE = 1'000'000;
        constexpr int CAPTURE_SCORE = 100'000; // + MVV-LVA
        constexpr int PROMOTION_SCORE = 90'000;
        constexpr int KILLER_SCORE = 80'000; // First killer, the second one gets one less
        constexpr int HISTORY_MAX = 50'000;  // History scores stay below the killers

        // How often the limits are checked, in nodes (power of 2 minus 1)
        constexpr uint64_t CHECK_INTERVAL = 2047;

        /**
         * @brief Whether a move captures a piece (en passant included).
         */
        inline bool isCapture(const Move& move) noexcept
        {
            return move.getMoveType() == MoveType::CAPTURE || move.getMoveType() == MoveType::EN_PASSANT;
        }

        /**
         * @brief Convert a mate score relative to the root into one relative to the position (to store it).
         */
        inline int scoreToTT(int score, int ply) noexcept
        {
            if (score >= MATE_BOUND)
                return score + ply;
            if (score <= -MATE_BOUND)
                return score - ply;
            return score;
        }

        /**
         * @brief Convert a stored mate score relative to the position into one relative to the root.
         */
        inline int scoreFromTT(int score, int ply) noexcept
        {
            if (score >= MATE_BOUND)
                return score - ply;
            if (score <= -MATE_BOUND)
                return score + ply;
            return score;
        }
    } // namespace

    Searcher::Searcher(std::size_t ttSizeMb)
        : m_tt(ttSizeMb)
        , m_pv(MAX_PLY)
    {
    }

    void Searcher::clear() noexcept
    {
        m_tt.clear();
        m_killers = {};
        m_history = {};
    }

    SearchResult Searcher::search(const Game& game, const SearchLimits& limits, const InfoCallback& onInfo)
    {
        m_game = game;
        m_stack.clear();
        m_hashes = game.getHashHistory();
        m_limits = limits;
        m_start = std::chrono::steady_clock::now();
        m_nodes = 0;
        m_stopped = false;
        m_canStop = false;
        m_stopRequested.store(false, std::memory_order_relaxed);
        m_killers = {};

        // Older history scores matter less
        for (auto& color : m_history)
            for (auto& from : color)
                for (int& score : from)
                    score /= 8;

        SearchResult result;

        // Nothing to search : the game is over
        if (m_game.m_moveList.size() == 0 || game.getStatus() != GameStatus::ONGOING)
        {
            result.score = m_game.m_state.m_isChecked ? -MATE : DRAW;
            return result;
        }

        // A safe default, in case the limits are reached before the first depth completes
        result.bestMove = *m_game.m_moveList.begin();

        const int maxDepth = std::clamp(limits.depth, 1, MAX_DEPTH);

        for (int depth = 1; depth <= maxDepth; depth++)
        {
            const int score = this->negamax(depth, 0, -INF, INF);

            if (m_stopped)
            {
                break;
            }

            result.depth = depth;
            result.score = score;
            result.pv.assign(m_pv[0].begin(), m_pv[0].begin() + m_pvLength[0]);
            if (!result.pv.empty())
            {
                result.bestMove = result.pv.front();
            }
            result.nodes = m_nodes;
            result.elapsed =
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_start);

            m_canStop = true;

            if (onInfo)
            {
                onInfo(result);
            }

            // A mate was found : searching deeper won't find a shorter one
            if (isMateScore(score) && MATE - std::abs(score) <= depth)
            {
                break;
            }

            // Not enough time left to complete the next depth (it usually takes longer than all the previous ones)
            if (limits.time.count() > 0 && result.elapsed * 2 > limits.time)
            {
                break;
            }
        }

        result.nodes = m_nodes;
        result.elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - m_start);

        return result;
    }

    bool Searcher::shouldStop() noexcept
    {
        if (m_stopped)
        {
            return true;
        }

        // The first depth always completes, so that the search returns a searched move
        if (!m_canStop || (m_nodes & CHECK_INTERVAL) != 0)
        {
            return false;
        }

        if (m_stopRequested.load(std::memory_order_relaxed) ||
            (m_limits.stop != nullptr && m_limits.stop->load(std::memory_order_relaxed)))
        {
            m_stopped = true;
        }
        else if (m_limits.nodes > 0 && m_nodes >= m_limits.nodes)
        {
            m_stopped = true;
        }
        else if (m_limits.time.count() > 0 && std::chrono::steady_clock::now() - m_start >= m_limits.time)
        {
            m_stopped = true;
        }

        return m_stopped;
    }

    void Searcher::makeMove(const Move& move)
    {
        m_stack.makeMove(m_game, move);
        m_game.m_moveList.generateAllMoves(m_game.m_state);
        m_hashes.push_back(m_game.getHash());
    }

    void Searcher::unmakeMove(const Move& move)
    {
        m_hashes.pop_back();
        m_stack.unmakeMove(m_game, move);
    }

    bool Searcher::isDraw() const noexcept
    {
        const board::State& state = m_game.m_state;

        if (state.m_halfMoveClock >= 100 || m_game.isInsufficientMaterial())
        {
            return true;
        }

        // Repetition : the same position, with the same side to move, since the last capture or pawn move
        const std::size_t size = m_hashes.size();
        const std::size_t window = std::min<std::size_t>(state.m_halfMoveClock, size - 1);
        const uint64_t current = m_hashes.back();

        for (std::size_t back = 4; back <= window; back += 2)
        {
            if (m_hashes[size - 1 - back] == current)
            {
                return true;
            }
        }

        return false;
    }

    void Searcher::scoreMoves(const Move& ttMove, int ply, std::array<int, 256>& scores) const noexcept
    {
        const board::State& state = m_game.m_state;
        const Color us = state.m_sideToMove;
        const Color them = state.getEnemyColor();

        std::size_t index = 0;
        for (const Move& move : m_game.m_moveList)
        {
            int score;

            if (move == ttMove)
            {
                score = TT_MOVE_SCORE;
            }
            else if (isCapture(move))
            {
                // Most valuable victim, least valuable attacker
                const Piece victim = move.getMoveType() == MoveType::EN_PASSANT
                                       ? Piece::PAWN
                                       : state.m_pieceAt[them][move.getToSquare()];
                score = CAPTURE_SCORE + PIECE_VALUES[victim] * 10 - PIECE_VALUES[move.getFromPiece()] / 10;
                if (move.isPromotion())
                {
                    score += PIECE_VALUES[move.getPromotionPiece()];
                }
            }
            else if (move.isPromotion())
            {
                score = PROMOTION_SCORE + PIECE_VALUES[move.getPromotionPiece()];
            }
            else if (move == m_killers[ply][0])
            {
                score = KILLER_SCORE;
            }
            else if (move == m_killers[ply][1])
            {
                score = KILLER_SCORE - 1;
            }
            else
            {
                score = m_history[us][move.getFromSquare()][move.getToSquare()];
            }

            scores[index++] = score;
        }
    }

    int Searcher::negamax(int depth, int ply, int alpha, int beta)
    {
        m_pvLength[ply] = ply;

        if (this->shouldStop())
        {
            return 0;
        }

        const board::State& state = m_game.m_state;
        const MoveList& legal = m_game.m_moveList;
        const bool inCheck = state.m_isChecked;

        // Checkmate or stalemate
        if (legal.size() == 0)
        {
            return inCheck ? -MATE + ply : DRAW;
        }

        if (ply > 0 && this->isDraw())
        {
            return DRAW;
        }

        if (ply >= static_cast<int>(MAX_PLY) - 1)
        {
            return evaluate(state);
        }

        // Escaping a check is forced : look one ply further
        if (inCheck)
        {
            depth++;
        }

        if (depth <= 0)
        {
            return this->quiescence(ply, alpha, beta);
        }

        m_nodes++;

        // Transposition table
        const uint64_t key = m_game.getHash();
        const bool pvNode = beta - alpha > 1;
        Move ttMove{};

        if (const TTEntry* entry = m_tt.probe(key))
        {
            ttMove = entry->move;

            if (ply > 0 && !pvNode && entry->depth >= depth)
            {
                const int ttScore = scoreFromTT(entry->score, ply);

                if (entry->bound == Bound::EXACT || (entry->bound == Bound::LOWER && ttScore >= beta) ||
                    (entry->bound == Bound::UPPER && ttScore <= alpha))
                {
                    return ttScore;
                }
            }
        }

        // Moves, best first (the list is copied : searching a move overwrites the game's one)
        MoveList moves = legal;
        const std::size_t count = moves.size();
        std::array<int, 256> scores;
        this->scoreMoves(ttMove, ply, scores);

        const int originalAlpha = alpha;
        int bestScore = -INF;
        Move bestMove{};

        for (std::size_t i = 0; i < count; i++)
        {
            // Pick the best remaining move
            std::size_t best = i;
            for (std::size_t j = i + 1; j < count; j++)
            {
                if (scores[j] > scores[best])
                    best = j;
            }
            std::swap(scores[i], scores[best]);
            std::swap(moves[i], moves[best]);
            const Move move = moves[i];

            this->makeMove(move);

            // Principal variation search : the first move with the full window, the others with a null
            // window, searched again with the full one if they turn out better
            int score;
            if (i == 0)
            {
                score = -this->negamax(depth - 1, ply + 1, -beta, -alpha);
            }
            else
            {
                score = -this->negamax(depth - 1, ply + 1, -alpha - 1, -alpha);
                if (score > alpha && score < beta)
                {
                    score = -this->negamax(depth - 1, ply + 1, -beta, -alpha);
                }
            }

            this->unmakeMove(move);

            if (m_stopped)
            {
                return 0;
            }

            if (score > bestScore)
            {
                bestScore = score;
                bestMove = move;

                if (score > alpha)
                {
                    alpha = score;

                    // This move followed by the child's principal variation
                    m_pv[ply][ply] = move;
                    for (int next = ply + 1; next < m_pvLength[ply + 1]; next++)
                    {
                        m_pv[ply][next] = m_pv[ply + 1][next];
                    }
                    m_pvLength[ply] = m_pvLength[ply + 1];

                    if (alpha >= beta)
                    {
                        // A quiet move refuting the opponent's move : remember it
                        if (!isCapture(move) && !move.isPromotion())
                        {
                            if (move != m_killers[ply][0])
                            {
                                m_killers[ply][1] = m_killers[ply][0];
                                m_killers[ply][0] = move;
                            }

                            int& history = m_history[state.m_sideToMove][move.getFromSquare()][move.getToSquare()];
                            history = std::min(history + depth * depth, HISTORY_MAX);
                        }
                        break;
                    }
                }
            }
        }

        const Bound bound = bestScore >= beta ? Bound::LOWER : bestScore > originalAlpha ? Bound::EXACT : Bound::UPPER;
        m_tt.store(key, bestMove, scoreToTT(bestScore, ply), depth, bound);

        return bestScore;
    }

    int Searcher::quiescence(int ply, int alpha, int beta)
    {
        m_pvLength[ply] = ply;

        if (this->shouldStop())
        {
            return 0;
        }

        m_nodes++;

        const board::State& state = m_game.m_state;
        const bool inCheck = state.m_isChecked;

        if (m_game.m_moveList.size() == 0)
        {
            return inCheck ? -MATE + ply : DRAW;
        }

        if (ply >= static_cast<int>(MAX_PLY) - 1)
        {
            return evaluate(state);
        }

        // Stand pat : the side to move can usually do at least as well as the current position,
        // by not capturing. Not when in check : every evasion must be searched
        int bestScore = -INF;
        if (!inCheck)
        {
            bestScore = evaluate(state);
            if (bestScore >= beta)
            {
                return bestScore;
            }
            alpha = std::max(alpha, bestScore);
        }

        // Captures and promotions (every move when in check), best first
        MoveList moves = m_game.m_moveList;
        const std::size_t count = moves.size();
        std::array<int, 256> scores;
        this->scoreMoves(Move{}, ply, scores);

        for (std::size_t i = 0; i < count; i++)
        {
            std::size_t best = i;
            for (std::size_t j = i + 1; j < count; j++)
            {
                if (scores[j] > scores[best])
                    best = j;
            }
            std::swap(scores[i], scores[best]);
            std::swap(moves[i], moves[best]);
            const Move move = moves[i];

            if (!inCheck && !isCapture(move) && !move.isPromotion())
            {
                // The remaining moves are quiet (captures and promotions are sorted first)
                break;
            }

            this->makeMove(move);
            const int score = -this->quiescence(ply + 1, -beta, -alpha);
            this->unmakeMove(move);

            if (m_stopped)
            {
                return 0;
            }

            if (score > bestScore)
            {
                bestScore = score;
                if (score > alpha)
                {
                    alpha = score;
                    if (alpha >= beta)
                    {
                        break;
                    }
                }
            }
        }

        return bestScore;
    }

} // namespace engine::search
