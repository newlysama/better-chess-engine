/**
 * @file      game.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Game API
 * Holds the current state, the current legal moves list, and
 * handles the different move requests.
 */

#ifndef GAME_H_
#define GAME_H_

#include <deque>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "engine/board/state.h"
#include "engine/game/move_list.h"
#include "logging/logging.h"

namespace engine::game
{
    // Necessaries to unmake a move
    struct UnmakeInfo
    {
        // State infos
        core::CastlingRights prevCastlingRights;
        int prevEpSquare;
        uint16_t prevHalfMoveClock;
        uint16_t prevFullMoveClock;

        // Capture / promotion infos
        core::Piece capPiece = core::Piece::UNKNOWN_PIECE;
        core::Color capColor = core::Color::UNKNOWN_COLOR;
        int capSquare = -1;

        // Kings
        bool prevIsChecked = false;
        bool prevIsDoubleCheked = false;
        bool prevIsCheckmate = false;

        // State bitboards
        board::Bitboard prevPinnedBB = board::Bitboard{0ULL};
        board::Bitboard prevTargetsBB = board::Bitboard{0ULL};
        board::Bitboard prevCheckersBB = board::Bitboard{0ULL};
        board::Bitboard prevBlockersBB = board::Bitboard{0ULL};

        // Hash
        uint64_t prevHash = 0ULL;
    };

    /**
     * @class Game
     * @brief Holds a game and its history, and handles the moves.
     *
     * @details
     * Two ways of playing moves coexist :
     * - playMove() / playUciMove() / undoMove() : moves actually played in the game. They are validated,
     *   recorded in an unbounded history and used to detect the end of the game (repetitions, etc...).
     * - makeMove() / unmakeMove() : raw moves used to explore positions (perft, search). The previous
     *   states are not stored in the game : a SearchStack, owned by the exploration, keeps them.
     */
    class Game
    {
      public:
        /**
         * @brief Constructor.
         */
        Game() noexcept;

        /**
         * @brief Constructor from FEN notation.
         *
         * @param [in] fenNotation : FEN string
         */
        Game(const std::string& fenNotation);

        /**
         * @brief Default destructor.
         */
        ~Game() noexcept = default;

        /**
         * @brief Make a move, without saving the previous state (the move can't be unmade).
         *
         * @param [in] move : The move to make
         */
        inline void makeMove(const game::Move& move) noexcept
        {
            this->makeMoveImpl<false>(move, nullptr);
        }

        /**
         * @brief Make a move, and save the previous state to be able to unmake it.
         * Used to explore positions, through a SearchStack.
         *
         * @param [in]  move       : The move to make
         * @param [out] unmakeInfo : Where to save the previous state
         */
        inline void makeMove(const game::Move& move, UnmakeInfo& unmakeInfo) noexcept
        {
            this->makeMoveImpl<true>(move, &unmakeInfo);
        }

        /**
         * @brief Make a null move : the side to move passes its turn (used by the search's null move pruning).
         * Never legal in a game, and never made when in check.
         *
         * @param [out] unmakeInfo : Where to save the previous state
         */
        void makeNullMove(UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Unmake a null move. The legal moves list is not restored.
         *
         * @param [in] unmakeInfo : The state saved when the null move was made
         */
        void unmakeNullMove(const UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Unmake a move (used in move simulation). The legal moves list is not restored.
         *
         * @param [in] move       : The move to unmake
         * @param [in] unmakeInfo : The state saved when the move was made
         */
        void unmakeMove(const game::Move& move, const UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Play a move in the actual game : checks that the move is legal, makes it,
         * generates the new legal moves and records the move in the game's history.
         *
         * @param [in] move : the move to play
         * @return nothing / error message if the game is over or the move is not legal
         */
        std::expected<void, std::string> playMove(const game::Move& move) noexcept;

        /**
         * @brief Play a move given in UCI notation in the actual game.
         *
         * @param [in] uci : the move in UCI notation (ex: "e2e4", "e7e8q")
         * @return nothing / error message if the input is invalid, the game is over or the move is not legal
         */
        std::expected<void, std::string> playUciMove(std::string_view uci) noexcept;

        /**
         * @brief Find the legal move matching a UCI notation in the current legal moves list.
         *
         * @param [in] uci : the move in UCI notation (ex: "e2e4", "e7e8q")
         * @return the matching legal move / error message if the input is invalid or the move is not legal
         */
        std::expected<game::Move, std::string> parseUciMove(std::string_view uci) const noexcept;

        /**
         * @brief Undo the last move played with playMove(), by replaying the
         * whole game from its starting position.
         *
         * @return bool : whether a move was undone (false if no move has been played)
         */
        bool undoMove() noexcept;

        /**
         * @brief Get the current status of the game.
         * Every status except ONGOING ends the game automatically.
         *
         * @return core::GameStatus : the game status
         */
        core::GameStatus getStatus() const noexcept;

        /**
         * @brief Check if the current position occurred at least 3 times
         * (a player can claim a draw).
         *
         * @return bool : whether the threefold repetition rule applies
         */
        bool isThreefoldRepetition() const noexcept;

        /**
         * @brief Check if no capture nor pawn move occurred in the last 50 moves
         * (a player can claim a draw).
         *
         * @return bool : whether the fifty moves rule applies
         */
        bool isFiftyMovesRule() const noexcept;

        /**
         * @brief Check if no player has enough material left to checkmate :
         * K vs K, K + minor piece vs K, or only bishops all standing on squares of the same color.
         *
         * @return bool : whether the material is insufficient
         */
        bool isInsufficientMaterial() const noexcept;

        /**
         * @brief Export the current position to FEN notation.
         *
         * @return std::string : the FEN string
         */
        inline std::string toFen() const noexcept
        {
            return m_state.toFen();
        }

        /**
         * @brief Get the FEN notation of the game's starting position.
         *
         * @return const std::string& : the FEN string
         */
        inline const std::string& getStartFen() const noexcept
        {
            return m_startFen;
        }

        /**
         * @brief Get the moves played in the game, in order.
         *
         * @return const std::vector<game::Move>& : the played moves
         */
        inline const std::vector<game::Move>& getHistory() const noexcept
        {
            return m_history;
        }

        /**
         * @brief Get the hash of each position reached with playMove(), in order : the starting position first,
         * the current position last. Used to detect repetitions.
         *
         * @return const std::vector<uint64_t>& : the hashes
         */
        inline const std::vector<uint64_t>& getHashHistory() const noexcept
        {
            return m_hashHistory;
        }

        /**
         * @brief Get the Zobrist hash of the current position, kept up to date by makeMove() / unmakeMove().
         * The en passant file is only hashed if an en passant capture is legal,
         * so the legal moves list must be up to date.
         *
         * @return uint64_t : the position's hash
         */
        inline uint64_t getHash() const noexcept
        {
            return m_state.m_hash ^ getEnPassantHash(m_state, m_moveList);
        }

        /**
         * @brief Get the Zobrist hash of the current position, given its legal moves (for a search keeping
         * its own lists).
         *
         * @param [in] moves : the legal moves of the current position
         * @return uint64_t : the position's hash
         */
        inline uint64_t getHash(const MoveList& moves) const noexcept
        {
            return m_state.m_hash ^ getEnPassantHash(m_state, moves);
        }

        /**
         * @brief Compute the Zobrist hash of the current position from scratch.
         * Slow : getHash() gives the same result, and is the one to use. Used to check it.
         *
         * @return uint64_t : the position's hash
         */
        inline uint64_t computeHash() const noexcept
        {
            return m_state.computeHash() ^ getEnPassantHash(m_state, m_moveList);
        }

        board::State m_state;      // Game's state
        game::MoveList m_moveList; // Legal move lists of the current m_halfMoveClock

      private:
        /**
         * @brief Make a move, and save the previous state if specified.
         *
         * @param [in]  move       : The move to make
         * @param [out] unmakeInfo : Where to save the previous state (only used if SAVE_STATE)
         * @tparam SAVE_STATE      : Whether to save the previous state
         */
        template <bool SAVE_STATE>
        void makeMoveImpl(const game::Move& move, [[maybe_unused]] UnmakeInfo* unmakeInfo) noexcept
        {
            using namespace engine::core;

            LOG_INFO("Move request: [From square: {}] - [To square: {}] - [Move type: {}] - [From piece: {}]",
                     utils::squareIndexToString(move.getFromSquare()), utils::squareIndexToString(move.getToSquare()),
                     utils::toString(move.getMoveType()), utils::toString(move.getFromPiece()));

            // Castling rights before the move, to update the hash
            const CastlingRights prevCastlingRights = m_state.m_castlingRights;

            // Save current state infos
            if constexpr (SAVE_STATE)
            {
                this->saveState(*unmakeInfo);
            }

            Color enemyColor = m_state.getEnemyColor();
            MoveType moveType = move.getMoveType();

            // If move is a capture, move the from piece and remove the target piece
            if (moveType == MoveType::CAPTURE)
            {
                int toSquare = move.getToSquare();
                Piece toRemove = m_state.m_pieceAt[enemyColor][toSquare];

                if constexpr (SAVE_STATE)
                {
                    unmakeInfo->capColor = enemyColor;
                    unmakeInfo->capSquare = toSquare;
                    unmakeInfo->capPiece = toRemove;
                }

                this->makeCapture(move, enemyColor, toRemove);
            }
            // If move is a castling, move to according rook
            else if (moveType == MoveType::CASTLE) [[unlikely]]
            {
                this->makeCastling(move);
            }
            // If move is an En Passant, remove the target piece
            else if (moveType == MoveType::EN_PASSANT) [[unlikely]]
            {
                int capSquare = m_state.m_sideToMove == Color::WHITE ? move.getToSquare() - 8 : move.getToSquare() + 8;

                if constexpr (SAVE_STATE)
                {
                    unmakeInfo->capColor = enemyColor;
                    unmakeInfo->capSquare = capSquare;
                    unmakeInfo->capPiece = Piece::PAWN;
                }

                this->makeEnPassant(move, enemyColor, capSquare);
            }
            // If no special move, just move the piece
            else
            {
                m_state.movePiece(move.getFromPiece(), move.getFromSquare(), move.getToSquare());
            }

            // If promotion piece is set, make promotion
            if (move.isPromotion()) [[unlikely]]
            {
                this->makePromotion(move);
            }

            this->update(move, enemyColor);

            // Pieces are hashed by State::setPiece() / unsetPiece() : hash the side to move and castling rights
            const board::zobrist::Keys& keys = board::zobrist::KEYS;
            m_state.m_hash ^=
                keys.side ^ keys.castling[prevCastlingRights & 0xF] ^ keys.castling[m_state.m_castlingRights & 0xF];
        }

        /**
         * @brief Save the parts of the state a move changes, to restore them when unmaking it.
         *
         * @param [out] unmakeInfo : Where to save them
         */
        inline void saveState(UnmakeInfo& unmakeInfo) const noexcept
        {
            unmakeInfo.prevHash = m_state.m_hash;

            unmakeInfo.capPiece = core::Piece::UNKNOWN_PIECE;
            unmakeInfo.capColor = core::Color::UNKNOWN_COLOR;
            unmakeInfo.capSquare = -1;

            unmakeInfo.prevCastlingRights = m_state.m_castlingRights;
            unmakeInfo.prevEpSquare = m_state.m_epSquare;
            unmakeInfo.prevHalfMoveClock = m_state.m_halfMoveClock;
            unmakeInfo.prevFullMoveClock = m_state.m_fullMoveClock;

            unmakeInfo.prevIsChecked = m_state.m_isChecked;
            unmakeInfo.prevIsDoubleCheked = m_state.m_isDoubleChecked;
            unmakeInfo.prevIsCheckmate = m_state.m_isCheckMate;

            unmakeInfo.prevPinnedBB = m_state.m_pinnedBB;
            unmakeInfo.prevTargetsBB = m_state.m_targetsBB;
            unmakeInfo.prevBlockersBB = m_state.m_blockersBB;
            unmakeInfo.prevCheckersBB = m_state.m_checkersBB;
        }

        /**
         * @brief Restore the parts of the state saved by saveState() (the pieces are restored by the caller).
         *
         * @param [in] unmakeInfo : The saved state
         */
        void restoreState(const UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Load a position from FEN notation, and reset the game's history.
         *
         * @param [in] fenNotation : FEN string
         */
        void loadFen(const std::string& fenNotation);

        /**
         * @brief Get the hash of the en passant file, if an en passant capture is legal (0 otherwise).
         * Positions only differ by their en passant square if the capture is actually possible.
         *
         * @param [in] state : the position
         * @param [in] moves : its legal moves
         * @return uint64_t : the en passant part of the position's hash
         */
        static uint64_t getEnPassantHash(const board::State& state, const MoveList& moves) noexcept;

        /**
         * @brief Count how many times the current position occurred in the game.
         *
         * @return std::size_t : number of occurrences, including the current one
         */
        std::size_t countRepetitions() const noexcept;

        std::string m_startFen;              // FEN of the game's starting position
        std::vector<game::Move> m_history;   // Moves played with playMove()
        std::vector<uint64_t> m_hashHistory; // Hash of each position reached (index 0 = starting position)

        /**
         * @brief Make a capture.
         *
         * @param [in] move       : capture move
         * @param [in] enemyColor : enemy color
         * @param [in] enemyPiece : enemy piece
         */
        void makeCapture(const game::Move& move, const core::Color& enemyColor, const core::Piece& enemyPiece) noexcept;

        /**
         * @brief Unmake a capture.
         *
         * @param [in] move       : capture move
         * @param [in] unmakeInfo : state infos to restore
         */
        void unmakeCapture(const game::Move& move, const UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Special function make castling move.
         *
         * @param [in] move : the castling move
         */
        void makeCastling(const game::Move& move) noexcept;

        /**
         * @brief Unmake a castling.
         *
         * @param [in] move       : castling move
         * @param [in] unmakeInfo : state infos to restore
         */
        void unmakeCastling(const game::Move& move) noexcept;

        /**
         * @brief Special function to make En Passant move.
         *
         * @param [in] move       : En Passant move
         * @param [in] enemyColor : color of the captured piece
         * @param [in] capSquare  : square of the captured piece
         */
        void makeEnPassant(const game::Move& move, const core::Color& enemyColor, const int& capSquare) noexcept;

        /**
         * @brief Unmake an En Passant.
         *
         * @param [in] move       : En Passant move
         * @param [in] unmakeInfo : state infos to restore
         */
        void unmakeEnPassant(const game::Move& move, const UnmakeInfo& unmakeInfo) noexcept;

        /**
         * @brief Asks user for promotion option and perform it.
         *
         * @param [in] move : move leading to promotion
         */
        void makePromotion(const game::Move& move) noexcept;

        /**
         * @brief Unmake a promotion.
         *
         * @param [in] move       : promotion move
         * @param [in] unmakeInfo : state infos to restore
         */
        void unmakePromotion(const game::Move& move) noexcept;

        /**
         * @brief Update game state after a move was played.
         *
         * @param [in] move       : the played move
         * @param [in] enemyColor : next team to play
         */
        void update(const game::Move& move, const core::Color& enemyColor) noexcept;
    };

} // namespace engine::game

#endif // GAME_H_