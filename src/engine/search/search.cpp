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
#include <cassert>
#include <cmath>
#include <utility>

#include "engine/search/evaluation.h"
#include "engine/search/see.h"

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
        constexpr int KILLER_SCORE = 80'000;        // First killer, the second one gets one less
        constexpr int HISTORY_MAX = 50'000;         // History scores stay below the killers
        constexpr int BAD_CAPTURE_SCORE = -100'000; // + MVV-LVA : captures losing material, after the quiet moves

        // Evaluation cache : 65,536 entries (512 KiB), indexed by the hash's low bits
        constexpr std::size_t EVAL_CACHE_SIZE = 1 << 16;
        constexpr uint64_t EVAL_CACHE_MASK = EVAL_CACHE_SIZE - 1;

        // Delta pruning : a capture that can't bring the score back near alpha, even with this margin, is skipped
        constexpr int DELTA_MARGIN = 200;

        // Null move pruning : minimum depth, and depth reduction (R = base + depth / divisor)
        constexpr int NULL_MOVE_MIN_DEPTH = 3;
        constexpr int NULL_MOVE_BASE_REDUCTION = 3;
        constexpr int NULL_MOVE_DEPTH_DIVISOR = 4;

        // Aspiration windows : first depth using them, and initial half-width
        constexpr int ASPIRATION_MIN_DEPTH = 5;
        constexpr int ASPIRATION_WINDOW = 25;

        // Reverse futility pruning : maximum depth, and margin per ply of depth
        constexpr int RFP_MAX_DEPTH = 6;
        constexpr int RFP_MARGIN = 80;

        // Futility pruning : maximum depth, and margin (base + per ply of depth)
        constexpr int FUTILITY_MAX_DEPTH = 3;
        constexpr int FUTILITY_BASE_MARGIN = 80;
        constexpr int FUTILITY_MARGIN = 100;

        // Late move reductions : minimum depth, and moves searched at full depth first
        constexpr int LMR_MIN_DEPTH = 3;
        constexpr std::size_t LMR_FULL_DEPTH_MOVES = 3;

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
         * @brief Whether a side has pieces other than pawns and its king. Without them, zugzwang is common :
         * passing could be better than any move, and the null move would wrongly cut.
         */
        inline bool hasNonPawnMaterial(const board::State& state, Color color) noexcept
        {
            return !(state.m_piecesBB[color][Piece::KNIGHT] | state.m_piecesBB[color][Piece::BISHOP] |
                     state.m_piecesBB[color][Piece::ROOK] | state.m_piecesBB[color][Piece::QUEEN])
                        .isEmpty();
        }

        /**
         * @brief Depth reduction of a late quiet move : the deeper the search and the later the move, the less
         * likely it is to be the best one, so the more it is reduced.
         *
         * @param [in] depth : remaining depth
         * @param [in] index : the move's rank in the ordered list (0 : first)
         * @return int : the reduction, in plies
         */
        inline int lateMoveReduction(int depth, std::size_t index) noexcept
        {
            static const auto TABLE = [] {
                std::array<std::array<int, 64>, MAX_DEPTH + 1> table{};
                for (int d = 1; d <= MAX_DEPTH; d++)
                {
                    for (std::size_t i = 1; i < 64; i++)
                    {
                        table[d][i] = static_cast<int>(0.75 + std::log(d) * std::log(static_cast<double>(i)) / 2.25);
                    }
                }
                return table;
            }();

            return TABLE[std::min(depth, MAX_DEPTH)][std::min<std::size_t>(index, 63)];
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
        : m_unmake(MAX_PLY)
        , m_moveLists(MAX_PLY)
        , m_tt(ttSizeMb)
        , m_evalCache(EVAL_CACHE_SIZE, 0ULL)
        , m_pv(MAX_PLY)
    {
    }

    int Searcher::staticEval() noexcept
    {
        // The evaluation only depends on the pieces and the side to move, which the hash covers. Its low bits pick
        // the entry, which holds its other bits : the whole hash is checked
        const uint64_t key = m_game.m_state.m_hash;
        uint64_t& entry = m_evalCache[key & EVAL_CACHE_MASK];
        if (entry != 0 && (entry & ~EVAL_CACHE_MASK) == (key & ~EVAL_CACHE_MASK))
        {
            return static_cast<int16_t>(entry & EVAL_CACHE_MASK);
        }

        const int eval = evaluate(m_game.m_state);
        if (eval >= INT16_MIN && eval <= INT16_MAX)
        {
            entry = (key & ~EVAL_CACHE_MASK) | static_cast<uint16_t>(eval);
        }
        return eval;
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
        m_made = 0;
        m_hashes = game.getHashHistory();
        m_tt.newSearch();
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
        int stability = 0; // Number of depths in a row with the same best move

        for (int depth = 1; depth <= maxDepth; depth++)
        {
            // Aspiration window : the score is usually close to the previous depth's one, and a narrow window
            // cuts more. If the score falls outside, widen the window on that side and search again
            int delta = ASPIRATION_WINDOW;
            int alpha = -INF;
            int beta = INF;
            if (depth >= ASPIRATION_MIN_DEPTH && !isMateScore(result.score))
            {
                alpha = std::max(result.score - delta, -INF);
                beta = std::min(result.score + delta, INF);
            }

            int score;
            while (true)
            {
                score = this->negamax(depth, 0, alpha, beta);

                if (m_stopped)
                {
                    break;
                }

                if (score <= alpha)
                {
                    beta = (alpha + beta) / 2;
                    alpha = std::max(score - delta, -INF);
                }
                else if (score >= beta)
                {
                    beta = std::min(score + delta, INF);
                }
                else
                {
                    break;
                }

                delta *= 2;
            }

            if (m_stopped)
            {
                break;
            }

            const std::optional<game::Move> previousBest = result.bestMove;
            result.depth = depth;
            result.score = score;
            result.pv.assign(m_pv[0].begin(), m_pv[0].begin() + m_pvLength[0]);
            if (!result.pv.empty())
            {
                result.bestMove = result.pv.front();
            }
            stability = (depth > 1 && result.bestMove == previousBest) ? std::min(stability + 1, 4) : 0;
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

            if (limits.softTime.count() > 0)
            {
                // A best move that keeps changing deserves more time, a stable one less
                static constexpr std::array<int, 5> STABILITY_PERCENT = {150, 120, 100, 85, 75};
                if (result.elapsed * 100 > limits.softTime * STABILITY_PERCENT[stability])
                {
                    break;
                }
            }
            // Not enough time left to complete the next depth (it usually takes longer than all the previous ones)
            else if (limits.time.count() > 0 && result.elapsed * 2 > limits.time)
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
        assert(m_made + 1 < MAX_PLY && "Searched line is deeper than MAX_PLY");
        m_game.makeMove(move, m_unmake[m_made]);
        m_game.m_state.computeCheckState();
        m_made++;
        m_hashes.push_back(m_game.m_state.m_hash); // Without en passant : set when the moves are generated
    }

    void Searcher::unmakeMove(const Move& move)
    {
        m_hashes.pop_back();
        m_made--;
        m_game.unmakeMove(move, m_unmake[m_made]);
    }

    void Searcher::makeNullMove()
    {
        assert(m_made + 1 < MAX_PLY && "Searched line is deeper than MAX_PLY");
        m_game.makeNullMove(m_unmake[m_made]);
        m_made++;
        m_hashes.push_back(m_game.m_state.m_hash); // Without en passant : set when the moves are generated
    }

    void Searcher::unmakeNullMove()
    {
        m_hashes.pop_back();
        m_made--;
        m_game.unmakeNullMove(m_unmake[m_made]);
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
        for (const Move& move : this->moves())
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
                // Captures losing material (static exchange evaluation) are searched last. Taking a piece worth
                // at least the capturing one can't lose material : no need for the exchange evaluation
                const bool good = SEE_VALUES[victim] >= SEE_VALUES[move.getFromPiece()] || see(state, move) >= 0;
                score = (good ? CAPTURE_SCORE : BAD_CAPTURE_SCORE) + PIECE_VALUES[victim] * 10 -
                        PIECE_VALUES[move.getFromPiece()] / 10;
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

    int Searcher::negamax(int depth, int ply, int alpha, int beta, bool allowNull)
    {
        m_pvLength[ply] = ply;

        if (this->shouldStop())
        {
            return 0;
        }

        const board::State& state = m_game.m_state;
        const bool inCheck = state.m_isChecked;

        // Leaves go to the quiescence search, which only generates the moves it needs. Not when in check : the
        // check extends the search, and a checkmate must be found. The hash has no en passant part (the moves
        // aren't generated) : it doesn't matter, a position can't repeat right after a pawn move
        if (depth <= 0 && !inCheck)
        {
            if (ply > 0 && this->isDraw())
            {
                return DRAW;
            }
            return this->quiescence(ply, alpha, beta);
        }

        MoveList& moves = this->moves();
        moves.generateAllMoves(m_game.m_state);
        m_hashes.back() = m_game.getHash(moves);

        // Checkmate or stalemate
        if (moves.size() == 0)
        {
            return inCheck ? -MATE + ply : DRAW;
        }

        if (ply > 0 && this->isDraw())
        {
            return DRAW;
        }

        if (ply >= static_cast<int>(MAX_PLY) - 1)
        {
            return this->staticEval();
        }

        // Escaping a check is forced : look one ply further
        if (inCheck)
        {
            depth++;
        }

        m_nodes++;

        // Transposition table
        const uint64_t key = m_hashes.back();
        const bool pvNode = beta - alpha > 1;
        Move ttMove{};

        if (const TTEntry* entry = m_tt.probe(key))
        {
            ttMove = entry->move;

            if (ply > 0 && !pvNode && entry->depth >= depth)
            {
                const int ttScore = scoreFromTT(entry->score, ply);

                if (entry->getBound() == Bound::EXACT || (entry->getBound() == Bound::LOWER && ttScore >= beta) ||
                    (entry->getBound() == Bound::UPPER && ttScore <= alpha))
                {
                    return ttScore;
                }
            }
        }

        // Static evaluation, for the pruning decisions (meaningless in check : every evasion is searched)
        const int staticEval = inCheck ? -INF : this->staticEval();

        // Reverse futility pruning : near the leaves, a position far above beta will most likely stay above it
        if (!pvNode && !inCheck && ply > 0 && depth <= RFP_MAX_DEPTH && !isMateScore(beta) &&
            staticEval - RFP_MARGIN * depth >= beta)
        {
            return staticEval;
        }

        // Null move pruning : if passing still keeps the score above beta, a real move would too (unless in
        // zugzwang), so a shallower search can prove the cutoff. Not in the principal variation, nor in check
        if (allowNull && !pvNode && !inCheck && ply > 0 && depth >= NULL_MOVE_MIN_DEPTH &&
            hasNonPawnMaterial(state, state.m_sideToMove) && staticEval >= beta)
        {
            const int reduction = NULL_MOVE_BASE_REDUCTION + depth / NULL_MOVE_DEPTH_DIVISOR;

            this->makeNullMove();
            const int score = -this->negamax(depth - 1 - reduction, ply + 1, -beta, -beta + 1, false);
            this->unmakeNullMove();

            if (m_stopped)
            {
                return 0;
            }

            if (score >= beta)
            {
                // A mate found after passing is not proven : don't return it
                return isMateScore(score) ? beta : score;
            }
        }

        // Moves, best first
        const std::size_t count = moves.size();
        std::array<int, 256> scores;
        this->scoreMoves(ttMove, ply, scores);

        const int originalAlpha = alpha;
        int bestScore = -INF;
        Move bestMove{};

        // Futility pruning : near the leaves, quiet moves can't bring a position far below alpha back above it
        const bool futile = !pvNode && !inCheck && depth <= FUTILITY_MAX_DEPTH && !isMateScore(alpha) &&
                            staticEval + FUTILITY_BASE_MARGIN + FUTILITY_MARGIN * depth <= alpha;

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

            // Quiet moves ordered by history only (not the TT move, nor a killer)
            const bool lateQuiet = !isCapture(move) && !move.isPromotion() && scores[i] < KILLER_SCORE - 1;

            this->makeMove(move);

            // Skip futile quiet moves, but not the first one, nor checking moves
            if (futile && i > 0 && lateQuiet && !m_game.m_state.m_isChecked)
            {
                this->unmakeMove(move);
                continue;
            }

            // Principal variation search : the first move with the full window, the others with a null
            // window, searched again with the full one if they turn out better
            int score;
            if (i == 0)
            {
                score = -this->negamax(depth - 1, ply + 1, -beta, -alpha);
            }
            else
            {
                // Late move reductions : late quiet moves are searched shallower first, and again at full depth
                // if they turn out better than expected. Not when in check, nor for checking moves
                int reduction = 0;
                if (depth >= LMR_MIN_DEPTH && i >= LMR_FULL_DEPTH_MOVES && lateQuiet && !inCheck &&
                    !m_game.m_state.m_isChecked)
                {
                    reduction = lateMoveReduction(depth, i) - (pvNode ? 1 : 0);
                    reduction = std::clamp(reduction, 0, depth - 2);
                }

                score = -this->negamax(depth - 1 - reduction, ply + 1, -alpha - 1, -alpha);
                if (reduction > 0 && score > alpha)
                {
                    score = -this->negamax(depth - 1, ply + 1, -alpha - 1, -alpha);
                }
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

        if (ply >= static_cast<int>(MAX_PLY) - 1)
        {
            return this->staticEval();
        }

        // Stand pat : the side to move can usually do at least as well as the current position,
        // by not capturing. Not when in check : every evasion must be searched
        int bestScore = -INF;
        if (!inCheck)
        {
            bestScore = this->staticEval();
            if (bestScore >= beta)
            {
                return bestScore;
            }
            alpha = std::max(alpha, bestScore);
        }

        // The moves are only needed now : most positions stop at the stand pat. In check, every evasion (a mate
        // is seen here); otherwise only the captures and promotions (a stalemate isn't seen without the other moves)
        MoveList& moves = this->moves();
        if (inCheck)
        {
            moves.generateAllMoves(m_game.m_state);
            if (moves.size() == 0)
            {
                return -MATE + ply;
            }
        }
        else
        {
            moves.generateCaptures(m_game.m_state);
        }

        // Captures and promotions (every move when in check), best first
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

            if (!inCheck && (scores[i] < 0 || (!isCapture(move) && !move.isPromotion())))
            {
                // The remaining moves are quiet moves or captures losing material (sorted after the others)
                break;
            }

            // Delta pruning : even winning the captured piece leaves the score far below alpha
            if (!inCheck && !move.isPromotion())
            {
                const Piece victim = move.getMoveType() == MoveType::EN_PASSANT
                                       ? Piece::PAWN
                                       : state.m_pieceAt[state.getEnemyColor()][move.getToSquare()];
                if (bestScore + PIECE_VALUES[victim] + DELTA_MARGIN <= alpha)
                {
                    continue;
                }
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
