/**
 * @file      test_search.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the search : mates, tactics, draws, limits.
 */

#include <thread>

#include "engine/search/search.h"
#include "test_utils.h"

namespace test
{
    using namespace engine::game;
    using namespace engine::search;
    using namespace std::chrono_literals;

    /**
     * @brief Search a position with a depth limit.
     */
    SearchResult searchDepth(const Game& game, int depth)
    {
        Searcher searcher(4);
        return searcher.search(game, SearchLimits{.depth = depth});
    }

    /**
     * @brief The best move found, in UCI notation ("none" if there is none).
     */
    std::string bestUci(const SearchResult& result)
    {
        return result.bestMove ? result.bestMove->toUci() : "none";
    }

    // ---------------------------------------------------------------------
    // 1. MATES
    // ---------------------------------------------------------------------

    TEST(SearchTest, FindsMateInOne)
    {
        // Back rank mate
        const SearchResult result = searchDepth(Game("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1"), 3);
        EXPECT_EQ(bestUci(result), "a1a8");
        EXPECT_EQ(result.score, MATE - 1);
    }

    TEST(SearchTest, FindsMateInTwo)
    {
        // 1. Rb7 Kg8 2. Rc8# (or 1. Rc7 Kg8 2. Rb8#)
        const SearchResult result = searchDepth(Game("7k/8/8/8/8/8/8/KRR5 w - - 0 1"), 5);
        EXPECT_EQ(result.score, MATE - 3);
        EXPECT_TRUE(bestUci(result) == "b1b7" || bestUci(result) == "c1c7") << bestUci(result);
    }

    TEST(SearchTest, ScholarsMate)
    {
        Game game(FEN_1);
        for (std::string_view uci : {"e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6"})
        {
            ASSERT_TRUE(game.playUciMove(uci).has_value());
        }

        const SearchResult result = searchDepth(game, 4);
        EXPECT_EQ(bestUci(result), "h5f7");
        EXPECT_EQ(result.score, MATE - 1);
    }

    TEST(SearchTest, SeesItIsBeingMated)
    {
        // Black can't avoid 1... Kg8 2. Rc8#
        const SearchResult result = searchDepth(Game("7k/1R6/8/8/8/8/8/K1R5 b - - 0 1"), 4);
        EXPECT_EQ(result.score, -(MATE - 2));
    }

    TEST(SearchTest, NoMoveWhenTheGameIsOver)
    {
        // Checkmated
        const SearchResult mated = searchDepth(Game("R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1"), 3);
        EXPECT_FALSE(mated.bestMove.has_value());
        EXPECT_EQ(mated.score, -MATE);

        // Stalemated
        const SearchResult stalemate = searchDepth(Game("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"), 3);
        EXPECT_FALSE(stalemate.bestMove.has_value());
        EXPECT_EQ(stalemate.score, DRAW);
    }

    // ---------------------------------------------------------------------
    // 2. TACTICS
    // ---------------------------------------------------------------------

    TEST(SearchTest, TakesAHangingQueen)
    {
        EXPECT_EQ(bestUci(searchDepth(Game("4k3/8/8/3q4/4P3/8/8/4K3 w - - 0 1"), 3)), "e4d5");
    }

    TEST(SearchTest, DoesNotTakeADefendedPawnWithTheQueen)
    {
        // Qxd5 cxd5 loses the queen : the quiescence search sees the recapture
        const SearchResult result = searchDepth(Game("4k3/8/2p5/3p4/8/8/3Q4/4K3 w - - 0 1"), 2);
        EXPECT_NE(bestUci(result), "d2d5");
        EXPECT_GT(result.score, 0);
    }

    TEST(SearchTest, PromotesToAQueen)
    {
        EXPECT_EQ(bestUci(searchDepth(Game("8/P6k/8/8/8/8/8/K7 w - - 0 1"), 3)), "a7a8q");
    }

    // ---------------------------------------------------------------------
    // 3. DRAWS
    // ---------------------------------------------------------------------

    TEST(SearchTest, TradesIntoInsufficientMaterial)
    {
        // A rook down, white takes the last black piece : king against king, a draw
        const SearchResult result = searchDepth(Game("8/8/8/8/8/8/3r4/3K2k1 w - - 0 1"), 3);
        EXPECT_EQ(bestUci(result), "d1d2");
        EXPECT_EQ(result.score, DRAW);
    }

    TEST(SearchTest, LosingSideRepeatsThePosition)
    {
        // A queen down, black goes back to a position already seen in the game : a draw by repetition
        Game game("7k/8/8/8/8/3Q4/8/K7 b - - 0 1");
        for (std::string_view uci : {"h8g8", "a1b1", "g8h8", "b1a1"})
        {
            ASSERT_TRUE(game.playUciMove(uci).has_value());
        }

        const SearchResult result = searchDepth(game, 4);
        EXPECT_EQ(bestUci(result), "h8g8");
        EXPECT_EQ(result.score, DRAW);
    }

    // ---------------------------------------------------------------------
    // 4. RESULT AND LIMITS
    // ---------------------------------------------------------------------

    TEST(SearchTest, ReturnsLegalMovesAndPrincipalVariations)
    {
        for (const std::string& fen : {FEN_1, FEN_2, FEN_3, FEN_4, FEN_5, FEN_6})
        {
            Game game(fen);
            const SearchResult result = searchDepth(game, 4);

            ASSERT_TRUE(result.bestMove.has_value()) << fen;
            EXPECT_TRUE(game.m_moveList.contains(*result.bestMove)) << fen;
            ASSERT_FALSE(result.pv.empty()) << fen;
            EXPECT_EQ(result.pv.front(), *result.bestMove) << fen;

            // The whole principal variation can be played
            for (const Move& move : result.pv)
            {
                ASSERT_TRUE(game.playMove(move).has_value()) << fen << " : " << move.toUci();
            }
        }
    }

    TEST(SearchTest, StopsAtTheDepthLimit)
    {
        std::vector<int> depths;
        Searcher searcher(4);
        const SearchResult result = searcher.search(Game(FEN_1), SearchLimits{.depth = 4},
                                                    [&](const SearchResult& info) { depths.push_back(info.depth); });

        EXPECT_EQ(result.depth, 4);
        EXPECT_EQ(depths, (std::vector<int>{1, 2, 3, 4}));
    }

    TEST(SearchTest, StopsAtTheTimeLimit)
    {
        Searcher searcher(4);
        const auto start = std::chrono::steady_clock::now();
        const SearchResult result = searcher.search(Game(FEN_2), SearchLimits{.time = 200ms});
        const auto elapsed = std::chrono::steady_clock::now() - start;

        EXPECT_TRUE(result.bestMove.has_value());
        EXPECT_GE(result.depth, 1);
        EXPECT_LT(elapsed, 400ms);
    }

    TEST(SearchTest, StopsAtTheNodesLimit)
    {
        Searcher searcher(4);
        const SearchResult result = searcher.search(Game(FEN_2), SearchLimits{.nodes = 20'000});

        EXPECT_TRUE(result.bestMove.has_value());
        EXPECT_LT(result.nodes, 30'000U);
    }

    TEST(SearchTest, StopsWhenAsked)
    {
        Searcher searcher(4);
        std::thread stopper([&] {
            std::this_thread::sleep_for(100ms);
            searcher.stop();
        });

        const auto start = std::chrono::steady_clock::now();
        const SearchResult result = searcher.search(Game(FEN_1), SearchLimits{});
        const auto elapsed = std::chrono::steady_clock::now() - start;
        stopper.join();

        EXPECT_TRUE(result.bestMove.has_value());
        EXPECT_LT(elapsed, 300ms);
    }

    TEST(SearchTest, AlwaysReturnsAMoveWithTinyLimits)
    {
        Searcher searcher(4);
        const SearchResult result = searcher.search(Game(FEN_1), SearchLimits{.time = 1ms});
        EXPECT_TRUE(result.bestMove.has_value());
    }

    TEST(SearchTest, DoesNotChangeTheGame)
    {
        Game game(FEN_2);
        const std::string fen = game.toFen();
        const uint64_t hash = game.getHash();

        searchDepth(game, 4);

        EXPECT_EQ(game.toFen(), fen);
        EXPECT_EQ(game.getHash(), hash);
    }

    // ---------------------------------------------------------------------
    // TRANSPOSITION TABLE
    // ---------------------------------------------------------------------

    // Keys that only differ in their high bits share a bucket
    constexpr uint64_t bucketKey(uint64_t n) noexcept
    {
        return 42ULL | (n << 56);
    }

    TEST(TranspositionTableTest, ABucketKeepsFourPositions)
    {
        TranspositionTable tt{1};
        for (uint64_t n = 1; n <= 4; n++)
        {
            tt.store(bucketKey(n), Move{}, static_cast<int>(n), 5, Bound::EXACT);
        }

        for (uint64_t n = 1; n <= 4; n++)
        {
            const TTEntry* entry = tt.probe(bucketKey(n));
            ASSERT_NE(entry, nullptr);
            EXPECT_EQ(entry->score, static_cast<int>(n));
            EXPECT_EQ(entry->getBound(), Bound::EXACT);
        }
    }

    TEST(TranspositionTableTest, OlderSearchesAreReplacedFirst)
    {
        TranspositionTable tt{1};
        for (uint64_t n = 1; n <= 4; n++)
        {
            tt.store(bucketKey(n), Move{}, 0, 5, Bound::LOWER);
        }

        tt.newSearch();
        for (uint64_t n = 5; n <= 8; n++)
        {
            tt.store(bucketKey(n), Move{}, 0, 1, Bound::UPPER);
        }

        for (uint64_t n = 1; n <= 4; n++)
        {
            EXPECT_EQ(tt.probe(bucketKey(n)), nullptr);
        }
        for (uint64_t n = 5; n <= 8; n++)
        {
            const TTEntry* entry = tt.probe(bucketKey(n));
            ASSERT_NE(entry, nullptr);
            EXPECT_EQ(entry->getBound(), Bound::UPPER); // The age doesn't change the bound
        }
    }

    TEST(TranspositionTableTest, KeepsADeeperSearchOfThePosition)
    {
        TranspositionTable tt{1};
        const Move move{12, 28, engine::core::MoveType::DOUBLE_PUSH, engine::core::Piece::PAWN};

        tt.store(bucketKey(1), move, 10, 8, Bound::LOWER);
        tt.store(bucketKey(1), Move{}, 20, 3, Bound::LOWER);
        EXPECT_EQ(tt.probe(bucketKey(1))->depth, 8);

        // A new search replaces it, keeping the known best move
        tt.newSearch();
        tt.store(bucketKey(1), Move{}, 20, 3, Bound::LOWER);
        EXPECT_EQ(tt.probe(bucketKey(1))->depth, 3);
        EXPECT_EQ(tt.probe(bucketKey(1))->move, move);
    }
} // namespace test
