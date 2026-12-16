/**
 * @file      test_evaluation.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the static evaluation.
 */

#include <cctype>

#include "engine/search/evaluation.h"
#include "test_utils.h"

namespace test
{
    using namespace engine::game;
    using engine::search::evaluate;

    /**
     * @brief Mirror a position : ranks upside down, colors swapped, the other side to move.
     */
    std::string mirrorFen(const std::string& fen)
    {
        std::istringstream iss(fen);
        std::string board, side, castling, ep, half, full;
        iss >> board >> side >> castling >> ep >> half >> full;

        auto swapCase = [](std::string text) {
            for (char& c : text)
                c = std::isupper(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(c))
                                                                : static_cast<char>(std::toupper(c));
            return text;
        };

        std::vector<std::string> ranks;
        std::istringstream rows(board);
        for (std::string rank; std::getline(rows, rank, '/');)
            ranks.insert(ranks.begin(), swapCase(rank));

        std::string mirrored;
        for (std::size_t i = 0; i < ranks.size(); i++)
            mirrored += (i ? "/" : "") + ranks[i];

        if (ep != "-")
            ep[1] = ep[1] == '3' ? '6' : '3';

        return mirrored + " " + (side == "w" ? "b" : "w") + " " + (castling == "-" ? "-" : swapCase(castling)) + " " +
               ep + " " + half + " " + full;
    }

    TEST(EvaluationTest, StartingPositionIsBalanced)
    {
        EXPECT_EQ(evaluate(Game(FEN_1).m_state), 0);
    }

    TEST(EvaluationTest, MirroredPositionsHaveTheSameScore)
    {
        // From the side to move's point of view, a position and its mirror are the same
        for (const std::string& fen :
             {FEN_2, FEN_3, FEN_4, FEN_5, FEN_6, std::string("8/P7/8/2k5/8/5n2/1K6/8 w - - 0 1"),
              std::string("r1bqk2r/ppp2ppp/2n5/3pP3/1b1P4/2N5/PP3PPP/R1BQKBNR b KQkq - 0 7")})
        {
            EXPECT_EQ(evaluate(Game(fen).m_state), evaluate(Game(mirrorFen(fen)).m_state)) << fen;
        }
    }

    TEST(EvaluationTest, ScoreIsFromTheSideToMovePointOfView)
    {
        const int white = evaluate(Game("4k3/8/8/8/8/8/8/3QK3 w - - 0 1").m_state);
        const int black = evaluate(Game("4k3/8/8/8/8/8/8/3QK3 b - - 0 1").m_state);
        EXPECT_GT(white, 800);
        EXPECT_EQ(black, -white);
    }

    TEST(EvaluationTest, MaterialMatters)
    {
        // A piece up is better than a pawn up, which is better than nothing
        const int pawn = evaluate(Game("4k3/pppp4/8/8/8/8/PPPPP3/4K3 w - - 0 1").m_state);
        const int knight = evaluate(Game("4k3/pppp4/8/8/8/8/PPPP4/1N2K3 w - - 0 1").m_state);
        EXPECT_GT(pawn, 0);
        EXPECT_GT(knight, pawn);
    }

    TEST(EvaluationTest, KingIsCentralizedInTheEndgame)
    {
        // With only pawns left, an active king is better
        const int central = evaluate(Game("4k3/p7/8/8/4K3/8/P7/8 w - - 0 1").m_state);
        const int corner = evaluate(Game("4k3/p7/8/8/8/8/P7/K7 w - - 0 1").m_state);
        EXPECT_GT(central, corner);
    }

} // namespace test
