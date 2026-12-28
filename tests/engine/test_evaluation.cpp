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

    TEST(EvaluationTest, BishopPairIsABonus)
    {
        // A bishop and a knight on the same squares : the knight alone is worth about 16 less in the end game
        const int pair = evaluate(Game("4k3/8/8/8/8/8/8/2B1KB2 w - - 0 1").m_state);
        const int bishopAndKnight = evaluate(Game("4k3/8/8/8/8/8/8/2B1KN2 w - - 0 1").m_state);
        EXPECT_GT(pair - bishopAndKnight, 40);
    }

    TEST(EvaluationTest, RookPrefersAnOpenFile)
    {
        // The same rook on d1 (open file) or e1 (semi-open : a black pawn on e7). Both see 6 squares up the file
        // (d6 is attacked by the e7 pawn) and their piece-square values are almost equal.
        const int open = evaluate(Game("r5k1/4p3/n7/8/8/N7/8/1K1R4 w - - 0 1").m_state);
        const int semiOpen = evaluate(Game("r5k1/4p3/n7/8/8/N7/8/1K2R3 w - - 0 1").m_state);
        EXPECT_GT(open - semiOpen, 6);
    }

    TEST(EvaluationTest, MobilityMatters)
    {
        // The same bishop on c1, blocked by its own pawns or free to move
        const int free = evaluate(Game("4k3/8/8/8/8/1P1P4/8/2B1K3 w - - 0 1").m_state);
        const int blocked = evaluate(Game("4k3/8/8/8/8/8/1P1P4/2B1K3 w - - 0 1").m_state);
        EXPECT_GT(free, blocked);
    }

    TEST(EvaluationTest, AttackedKingIsInDanger)
    {
        // The black rook moves from d8 to e8, joining the queen's attack on the king's surroundings (e1, e2), or not
        // when the queen is far : everything but the attack on the king is the same in both differences
        auto score = [](const std::string& fen) { return evaluate(Game(fen).m_state); };
        const int withQueen =
            score("4r1k1/5ppp/8/8/8/7q/5PPP/RNB2K2 w - - 0 1") - score("3r2k1/5ppp/8/8/8/7q/5PPP/RNB2K2 w - - 0 1");
        const int queenFar =
            score("4r1k1/5ppp/8/8/8/q7/5PPP/RNB2K2 w - - 0 1") - score("3r2k1/5ppp/8/8/8/q7/5PPP/RNB2K2 w - - 0 1");
        EXPECT_LT(withQueen - queenFar, -5);
    }

    TEST(EvaluationTest, PawnShieldProtectsTheKing)
    {
        // The f, g and h pawns move from the 2nd rank to the 4th, in front of the king (g1) or far from it (b1) :
        // everything but the pawn shield is the same in both differences
        auto score = [](const std::string& fen) { return evaluate(Game(fen).m_state); };
        const int nearKing =
            score("k2rq3/8/8/8/3NN3/8/5PPP/6K1 w - - 0 1") - score("k2rq3/8/8/8/3NNPPP/8/8/6K1 w - - 0 1");
        const int farFromKing =
            score("k2rq3/8/8/8/3NN3/8/5PPP/1K6 w - - 0 1") - score("k2rq3/8/8/8/3NNPPP/8/8/1K6 w - - 0 1");
        EXPECT_GT(nearKing - farFromKing, 5);
    }

} // namespace test
