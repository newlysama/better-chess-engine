/**
 * @file      game.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Game class implementation.
 */

#include "engine/game/game.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <exception>
#include <format>

#include "engine/board/zobrist.h"
#include "utils/enums_to_string.h"
#include "utils/utils.h"

namespace engine::game
{

    using namespace engine::core;
    using namespace engine::board;

    Game::Game() noexcept
        : m_state(State{})
        , m_moveList(MoveList{})
        , m_startFen(START_FEN)
    {
        m_moveList.generateAllMoves(m_state);
        m_hashHistory.push_back(this->getHash());
    }

    Game::Game(const std::string& fenNotation)
        : m_moveList(MoveList{})
    {
        this->loadFen(fenNotation);
    }

    void Game::loadFen(const std::string& fenNotation)
    {
        std::array<std::string, 6> parts;
        std::string token;
        std::istringstream iss(fenNotation);

        for (std::size_t i = 0; i < 6; i++)
        {
            if (!std::getline(iss, token, ' '))
            {
                throw std::invalid_argument("FEN error: less than 6 space-separated fields.");
            }

            parts[i] = token;
        }

        m_state = State{parts};

        m_moveList.generateAllMoves(m_state);

        m_startFen = fenNotation;
        m_history.clear();
        m_hashHistory.clear();
        m_hashHistory.push_back(this->getHash());
    }

    void Game::makeCapture(const Move& move, const Color& enemyColor, const Piece& enemyPiece) noexcept
    {
        // Check if we capture a rook, which would remove a castling right
        if (enemyPiece == Piece::ROOK)
        {
            for (const auto& [square, right] : m_state.m_rookCastlingMap)
            {
                bool rightIsWhite =
                    (right == core::Castling::WHITE_KING_SIDE || right == core::Castling::WHITE_QUEEN_SIDE);
                if ((rightIsWhite && enemyColor == core::Color::WHITE) ||
                    (!rightIsWhite && enemyColor == core::Color::BLACK))
                {
                    if (move.getToSquare() == square)
                    {
                        m_state.m_castlingRights &= ~(1U << right);
                        break;
                    }
                }
            }
        }

        m_state.unsetPiece(enemyColor, enemyPiece, move.getToSquare());
        m_state.movePiece(move.getFromPiece(), move.getFromSquare(), move.getToSquare());

        LOG_INFO("{} {} captured by {} {}", utils::toString(enemyColor), utils::toString(enemyPiece),
                 utils::toString(m_state.m_sideToMove), utils::toString(move.getFromPiece()));
    }

    void Game::unmakeCapture(const Move& move, const UnmakeInfo& unmakeInfo) noexcept
    {
        m_state.movePiece<false>(move.getFromPiece(), move.getToSquare(), move.getFromSquare());
        m_state.setPiece<false>(unmakeInfo.capColor, unmakeInfo.capPiece, unmakeInfo.capSquare);

        LOG_INFO("Unmade {} {} ({}) capture on {} {} ({})", utils::toString(m_state.m_sideToMove),
                 utils::toString(move.getFromPiece()), utils::squareIndexToString(move.getFromSquare()),
                 utils::toString(unmakeInfo.capColor), utils::toString(unmakeInfo.capPiece),
                 utils::squareIndexToString(unmakeInfo.capSquare));
    }

    void Game::makeCastling(const Move& move) noexcept
    {
        // Move the king
        m_state.movePiece(move.getFromPiece(), move.getFromSquare(), move.getToSquare());

        // Move the rook
        switch (move.getCastlingType())
        {
        case Castling::WHITE_KING_SIDE:
            m_state.movePiece(Piece::ROOK, 7, 5);
            break;
        case Castling::WHITE_QUEEN_SIDE:
            m_state.movePiece(Piece::ROOK, 0, 3);
            break;
        case Castling::BLACK_KING_SIDE:
            m_state.movePiece(Piece::ROOK, 63, 61);
            break;
        case Castling::BLACK_QUEEN_SIDE:
            m_state.movePiece(Piece::ROOK, 56, 59);
            break;
        default:
            LOG_ERROR("Move castling type is invalid: {}", utils::toString(move.getCastlingType()));
            break;
        }

        LOG_INFO("Performed {} castling", utils::toString(move.getCastlingType()));
    }

    void Game::unmakeCastling(const Move& move) noexcept
    {
        // Move the king
        m_state.movePiece<false>(move.getFromPiece(), move.getToSquare(), move.getFromSquare());

        // Move the rook
        switch (move.getCastlingType())
        {
        case Castling::WHITE_KING_SIDE:
            m_state.movePiece<false>(Piece::ROOK, 5, 7);
            break;
        case Castling::WHITE_QUEEN_SIDE:
            m_state.movePiece<false>(Piece::ROOK, 3, 0);
            break;
        case Castling::BLACK_KING_SIDE:
            m_state.movePiece<false>(Piece::ROOK, 61, 63);
            break;
        case Castling::BLACK_QUEEN_SIDE:
            m_state.movePiece<false>(Piece::ROOK, 59, 56);
            break;
        default:
            LOG_ERROR("Move castling type is invalid: {}", utils::toString(move.getCastlingType()));
            break;
        }

        LOG_INFO("Unmade {} castling", utils::toString(move.getCastlingType()));
    }

    void Game::makeEnPassant(const Move& move, const Color& enemyColor, const int& capturedSquare) noexcept
    {
        // Move the pawn performing enPassant
        m_state.movePiece(move.getFromPiece(), move.getFromSquare(), move.getToSquare());

        // Determine enPassant captured piece's square
        m_state.unsetPiece(enemyColor, Piece::PAWN, capturedSquare);

        LOG_INFO("Performed En Passant");
    }

    void Game::unmakeEnPassant(const Move& move, const UnmakeInfo& unmakeInfo) noexcept
    {
        m_state.movePiece<false>(move.getFromPiece(), move.getToSquare(), move.getFromSquare());
        m_state.setPiece<false>(unmakeInfo.capColor, Piece::PAWN, unmakeInfo.capSquare);

        LOG_INFO("Unmade En Passant");
    }

    void Game::makePromotion(const game::Move& move) noexcept
    {
        if (move.getToSquare() >= 56) // Rank 8 = White promotion
        {
            m_state.unsetPiece(Color::WHITE, Piece::PAWN, move.getToSquare());
            m_state.setPiece(Color::WHITE, move.getPromotionPiece(), move.getToSquare());

            LOG_INFO("Performed White Promotion");
        }
        else // Black promotion
        {
            m_state.unsetPiece(Color::BLACK, Piece::PAWN, move.getToSquare());
            m_state.setPiece(Color::BLACK, move.getPromotionPiece(), move.getToSquare());

            LOG_INFO("Performed Black Promotion");
        }
    }

    void Game::unmakePromotion(const game::Move& move) noexcept
    {
        // Back to a pawn on the destination square : unmaking the move then brings it back to its square
        m_state.unsetPiece<false>(m_state.m_sideToMove, move.getPromotionPiece(), move.getToSquare());
        m_state.setPiece<false>(m_state.m_sideToMove, Piece::PAWN, move.getToSquare());

        LOG_INFO("Unmade Promotion");
    }

    void Game::update(const Move& move, const Color& enemyColor) noexcept
    {
        MoveType moveType = move.getMoveType();

        if (moveType == MoveType::CAPTURE || move.getFromPiece() == Piece::PAWN)
        {
            m_state.m_halfMoveClock = 0;
        }
        else
        {
            m_state.m_halfMoveClock++;
        }

        // If black just played, increase full move clock
        if (m_state.m_sideToMove == Color::BLACK)
        {
            m_state.m_fullMoveClock++;
        }

        // If pawn double push was played, set enPassant square
        if (moveType == MoveType::DOUBLE_PUSH)
        {
            m_state.m_epSquare = (move.getFromSquare() + move.getToSquare()) >> 1;
        }
        // If enPassant square was set and we didn't double push, set it back to -1
        else if (m_state.m_epSquare != -1)
        {
            m_state.m_epSquare = -1;
        }

        m_state.m_sideToMove = enemyColor;
    }

    void Game::unmakeMove(const game::Move& move, const UnmakeInfo& unmakeInfo) noexcept
    {
        LOG_INFO("Unmake move request: [From square: {}] - [To square: {}] - [Move type: {}] - [From piece: {}]",
                 utils::squareIndexToString(move.getFromSquare()), utils::squareIndexToString(move.getToSquare()),
                 utils::toString(move.getMoveType()), utils::toString(move.getFromPiece()));

        m_state.m_sideToMove = m_state.getEnemyColor();

        MoveType moveType = move.getMoveType();

        // Check promotion first because the original
        // fromPiece of the move has been replaced
        if (move.isPromotion()) [[unlikely]]
        {
            this->unmakePromotion(move);
        }
        if (moveType == MoveType::CAPTURE)
        {
            this->unmakeCapture(move, unmakeInfo);
        }
        else if (moveType == MoveType::CASTLE) [[unlikely]]
        {
            this->unmakeCastling(move);
        }
        else if (moveType == MoveType::EN_PASSANT) [[unlikely]]
        {
            this->unmakeEnPassant(move, unmakeInfo);
        }
        else
        {
            m_state.movePiece<false>(move.getFromPiece(), move.getToSquare(), move.getFromSquare());
        }

        this->restoreState(unmakeInfo);
    }

    void Game::restoreState(const UnmakeInfo& unmakeInfo) noexcept
    {
        m_state.m_castlingRights = unmakeInfo.prevCastlingRights;
        m_state.m_halfMoveClock = unmakeInfo.prevHalfMoveClock;
        m_state.m_fullMoveClock = unmakeInfo.prevFullMoveClock;
        m_state.m_epSquare = unmakeInfo.prevEpSquare;

        m_state.m_isChecked = unmakeInfo.prevIsChecked;
        m_state.m_isDoubleChecked = unmakeInfo.prevIsDoubleCheked;
        m_state.m_isCheckMate = unmakeInfo.prevIsCheckmate;

        m_state.m_pinnedBB = unmakeInfo.prevPinnedBB;
        m_state.m_targetsBB = unmakeInfo.prevTargetsBB;
        m_state.m_checkersBB = unmakeInfo.prevCheckersBB;
        m_state.m_blockersBB = unmakeInfo.prevBlockersBB;

        m_state.m_hash = unmakeInfo.prevHash;
    }

    void Game::makeNullMove(UnmakeInfo& unmakeInfo) noexcept
    {
        assert(!m_state.m_isChecked && "A null move can't be made when in check");

        this->saveState(unmakeInfo);

        // Passing is like a quiet move that moves no piece : no en passant capture, one more half move
        m_state.m_epSquare = -1;
        m_state.m_halfMoveClock++;
        if (m_state.m_sideToMove == Color::BLACK)
        {
            m_state.m_fullMoveClock++;
        }

        m_state.m_sideToMove = m_state.getEnemyColor();
        m_state.m_hash ^= board::zobrist::KEYS.side;
    }

    void Game::unmakeNullMove(const UnmakeInfo& unmakeInfo) noexcept
    {
        m_state.m_sideToMove = m_state.getEnemyColor();
        this->restoreState(unmakeInfo);
    }

    std::expected<void, std::string> Game::playMove(const Move& move) noexcept
    {
        GameStatus status = this->getStatus();
        if (status != GameStatus::ONGOING)
        {
            return std::unexpected(std::format("Game is over: {}", utils::toString(status)));
        }

        if (!m_moveList.contains(move))
        {
            return std::unexpected(std::format("Move is not legal: {}", move.toUci()));
        }

        this->makeMove(move);
        m_moveList.generateAllMoves(m_state);

        m_history.push_back(move);
        m_hashHistory.push_back(this->getHash());
        assert(this->getHash() == this->computeHash() && "Incremental hash out of sync");

        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Game::playUciMove(std::string_view uci) noexcept
    {
        std::expected<Move, std::string> move = this->parseUciMove(uci);

        if (!move)
        {
            return std::unexpected(move.error());
        }

        return this->playMove(move.value());
    }

    std::expected<Move, std::string> Game::parseUciMove(std::string_view uci) const noexcept
    {
        if (uci.size() != 4 && uci.size() != 5)
        {
            return std::unexpected(std::format("Invalid UCI move size: {}", uci.size()));
        }

        // Check that both squares exist
        auto fromIt = SQUARE_INDEX.find(uci.substr(0, 2));
        auto toIt = SQUARE_INDEX.find(uci.substr(2, 2));

        if (fromIt == SQUARE_INDEX.end() || toIt == SQUARE_INDEX.end())
        {
            return std::unexpected(std::format("Invalid UCI move squares: {}", uci));
        }

        // Check the promotion piece, if any
        Piece promotion = Piece::UNKNOWN_PIECE;
        if (uci.size() == 5)
        {
            std::pair<Color, Piece> pair = utils::fenCharToPiece(uci[4]);

            if (pair.first != Color::BLACK || pair.second == Piece::PAWN || pair.second == Piece::KING)
            {
                return std::unexpected(std::format("Invalid UCI promotion piece: {}", uci[4]));
            }

            promotion = pair.second;
        }

        for (const Move& move : m_moveList)
        {
            if (move.getFromSquare() != fromIt->second || move.getToSquare() != toIt->second)
            {
                continue;
            }

            if (move.isPromotion() != (promotion != Piece::UNKNOWN_PIECE))
            {
                return std::unexpected(move.isPromotion() ? std::format("Missing promotion piece: {}", uci)
                                                          : std::format("Move is not a promotion: {}", uci));
            }

            if (!move.isPromotion() || move.getPromotionPiece() == promotion)
            {
                return move;
            }
        }

        return std::unexpected(std::format("Move is not legal: {}", uci));
    }

    bool Game::undoMove() noexcept
    {
        if (m_history.empty())
        {
            return false;
        }

        std::vector<Move> moves = std::move(m_history);
        moves.pop_back();

        // The starting FEN was already parsed once, so it is valid
        this->loadFen(m_startFen);

        for (const Move& move : moves)
        {
            [[maybe_unused]] auto played = this->playMove(move);
            assert(played.has_value());
        }

        LOG_INFO("Undid last move, {} moves replayed", moves.size());

        return true;
    }

    GameStatus Game::getStatus() const noexcept
    {
        if (m_state.m_isCheckMate)
        {
            return GameStatus::CHECKMATE;
        }

        if (m_moveList.size() == 0)
        {
            return GameStatus::STALEMATE;
        }

        if (this->isInsufficientMaterial())
        {
            return GameStatus::INSUFFICIENT_MATERIAL;
        }

        if (this->countRepetitions() >= 5)
        {
            return GameStatus::FIVEFOLD_REPETITION;
        }

        if (m_state.m_halfMoveClock >= 150)
        {
            return GameStatus::SEVENTY_FIVE_MOVES;
        }

        return GameStatus::ONGOING;
    }

    bool Game::isThreefoldRepetition() const noexcept
    {
        return this->countRepetitions() >= 3;
    }

    bool Game::isFiftyMovesRule() const noexcept
    {
        return m_state.m_halfMoveClock >= 100;
    }

    bool Game::isInsufficientMaterial() const noexcept
    {
        // Squares a1, c1, ..., b2, d2, ...
        constexpr uint64_t DARK_SQUARES = 0xAA55'AA55'AA55'AA55ULL;

        const PiecesBitboards& bb = m_state.m_piecesBB;
        uint64_t knights = 0ULL;
        uint64_t bishops = 0ULL;

        for (Color color : {Color::WHITE, Color::BLACK})
        {
            // Pawns, rooks and queens can always lead to a checkmate
            if ((bb[color][Piece::PAWN].m_data | bb[color][Piece::ROOK].m_data | bb[color][Piece::QUEEN].m_data) != 0)
            {
                return false;
            }

            knights |= bb[color][Piece::KNIGHT].m_data;
            bishops |= bb[color][Piece::BISHOP].m_data;
        }

        // K vs K, or K + minor piece vs K
        if (std::popcount(knights | bishops) <= 1)
        {
            return true;
        }

        // Only bishops, all on squares of the same color
        return knights == 0ULL && ((bishops & DARK_SQUARES) == 0ULL || (bishops & ~DARK_SQUARES) == 0ULL);
    }

    uint64_t Game::getEnPassantHash(const State& state, const MoveList& moves) noexcept
    {
        for (const Move& move : moves)
        {
            if (move.getMoveType() == MoveType::EN_PASSANT)
            {
                return zobrist::KEYS.epFile[State::getFileIndex(state.m_epSquare)];
            }
        }

        return 0ULL;
    }

    std::size_t Game::countRepetitions() const noexcept
    {
        // Positions can't repeat across a capture or a pawn move,
        // so only look at the last m_halfMoveClock positions
        const std::size_t window = std::min<std::size_t>(m_state.m_halfMoveClock + 1, m_hashHistory.size());
        const uint64_t current = m_hashHistory.back();

        return static_cast<std::size_t>(
            std::count(m_hashHistory.end() - static_cast<std::ptrdiff_t>(window), m_hashHistory.end(), current));
    }
} // namespace engine::game