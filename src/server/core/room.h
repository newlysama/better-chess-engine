/**
 * @file      room.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Online game room : seats, spectators, game rules and results.
 */

#ifndef ROOM_H_
#define ROOM_H_

#include <array>
#include <chrono>
#include <expected>
#include <optional>
#include <set>
#include <string>
#include <string_view>

#include "engine/core/enums.h"
#include "engine/game/game.h"
#include "server/core/engine_player.h"

namespace server::core
{
    using Clock = std::chrono::steady_clock;

    /**
     * @struct TimeControl
     * @brief Time of each player for the whole game, and time added after each move.
     */
    struct TimeControl
    {
        std::chrono::milliseconds initial;   // Time of each player at the start
        std::chrono::milliseconds increment; // Time added after each move
    };

    /**
     * @brief Parse one of the offered time controls : "3+2", "5+3", "10+5" or "15+10" (minutes + seconds).
     *
     * @param [in] text : the time control
     * @return the time control / nothing if it is not offered
     */
    std::optional<TimeControl> parseTimeControl(std::string_view text) noexcept;

    /**
     * @brief Whether a player has the material to checkmate : a pawn, a rook, a queen or two minor pieces.
     * shortcut: K+N or K+B can still help-mate an opponent with pieces (FIDE rule), counted as a draw here.
     *
     * @param [in] game  : the game
     * @param [in] color : the player
     * @return whether a checkmate is possible
     */
    bool canCheckmate(const engine::game::Game& game, engine::core::Color color) noexcept;

    /**
     * @enum  RoomPhase
     * @brief Enum of a room's lifecycle phases.
     */
    enum class RoomPhase
    {
        WAITING = 0,  // Waiting for a second player
        PLAYING = 1,  // Both seats are taken, the game is running
        FINISHED = 2, // The game is over
    };

    /**
     * @enum  EndReason
     * @brief Enum of the reasons a game can end with.
     */
    enum class EndReason
    {
        NONE = 0,
        CHECKMATE = 1,
        STALEMATE = 2,
        INSUFFICIENT_MATERIAL = 3,
        FIVEFOLD_REPETITION = 4,
        SEVENTY_FIVE_MOVES = 5,
        THREEFOLD_REPETITION = 6, // Claimed by a player
        FIFTY_MOVES = 7,          // Claimed by a player
        RESIGNATION = 8,
        AGREEMENT = 9,
        TIMEOUT = 10, // A player ran out of time
    };

    /**
     * @class Room
     * @brief Holds an online game : the players' seats, the spectators, the game and its result.
     *
     * @details
     * Players and spectators are identified by their session token. The room only enforces the
     * game rules (whose turn it is, draw offers, results) : identities and connections are
     * handled by the Lobby.
     */
    class Room
    {
      public:
        /**
         * @brief Constructor.
         *
         * @param [in] code : the room's invitation code
         */
        explicit Room(std::string code, std::optional<TimeControl> timeControl = std::nullopt) noexcept;

        /**
         * @brief Default destructor.
         */
        ~Room() noexcept = default;

        /*----------------------------------------*
         *                 SEATS                  *
         *----------------------------------------*/

        /**
         * @brief Seat a player. The game starts once both seats are taken.
         *
         * @param [in] token : the player's session token
         * @param [in] color : the requested seat
         * @param [in] now   : current time, the clock starts with the game
         * @return nothing / error message if the room is not waiting or the seat is taken
         */
        std::expected<void, std::string> takeSeat(const std::string& token, engine::core::Color color,
                                                  Clock::time_point now = Clock::now()) noexcept;

        /**
         * @brief Free a player's seat. Only possible before the game starts.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if the game started or the player has no seat
         */
        std::expected<void, std::string> releaseSeat(const std::string& token) noexcept;

        /**
         * @brief Get the first free seat, if any (White first).
         *
         * @return std::optional<Color> : the free seat
         */
        std::optional<engine::core::Color> getFreeSeat() const noexcept;

        /**
         * @brief Get the color of a seated player.
         *
         * @param [in] token : the player's session token
         * @return std::optional<Color> : the player's color, or nothing if the player has no seat
         */
        std::optional<engine::core::Color> getColorOf(const std::string& token) const noexcept;

        /**
         * @brief Get the token of the player seated on a color.
         *
         * @param [in] color : the seat
         * @return const std::optional<std::string>& : the player's token, or nothing if the seat is free
         */
        const std::optional<std::string>& getSeat(engine::core::Color color) const noexcept;

        /*----------------------------------------*
         *               SPECTATORS               *
         *----------------------------------------*/

        /**
         * @brief Add a spectator. Seated players can't spectate their own room.
         *
         * @param [in] token : the spectator's session token
         * @return nothing / error message if the player is seated in this room
         */
        std::expected<void, std::string> addSpectator(const std::string& token) noexcept;

        /**
         * @brief Remove a spectator.
         *
         * @param [in] token : the spectator's session token
         * @return bool : whether the spectator was in the room
         */
        bool removeSpectator(const std::string& token) noexcept;

        /**
         * @brief Get the spectators' tokens.
         *
         * @return const std::set<std::string>& : the spectators
         */
        const std::set<std::string>& getSpectators() const noexcept;

        /*----------------------------------------*
         *                 ACTIONS                *
         *----------------------------------------*/

        /**
         * @brief Play a move given in UCI notation, ending the game if needed.
         * Cancels any pending draw offer.
         *
         * @param [in] token : the player's session token
         * @param [in] uci   : the move in UCI notation
         * @param [in] now   : current time, to update the clock
         * @return nothing / error message if it is not the player's turn, the move is not legal or the time is up
         */
        std::expected<void, std::string> playMove(const std::string& token, std::string_view uci,
                                                  Clock::time_point now = Clock::now()) noexcept;

        /**
         * @brief Resign the game : the opponent wins.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if the player can't resign
         */
        std::expected<void, std::string> resign(const std::string& token) noexcept;

        /**
         * @brief Offer a draw to the opponent. Offering while the opponent's offer is pending accepts it.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if the player already has a pending offer
         */
        std::expected<void, std::string> offerDraw(const std::string& token) noexcept;

        /**
         * @brief Accept the opponent's draw offer.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if the opponent has no pending offer
         */
        std::expected<void, std::string> acceptDraw(const std::string& token) noexcept;

        /**
         * @brief Decline the opponent's draw offer.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if the opponent has no pending offer
         */
        std::expected<void, std::string> declineDraw(const std::string& token) noexcept;

        /**
         * @brief Claim a draw by threefold repetition or fifty moves rule.
         *
         * @param [in] token : the player's session token
         * @return nothing / error message if no draw can be claimed
         */
        std::expected<void, std::string> claimDraw(const std::string& token) noexcept;

        /*----------------------------------------*
         *                GETTERS                 *
         *----------------------------------------*/

        inline const std::string& getCode() const noexcept
        {
            return m_code;
        }

        inline RoomPhase getPhase() const noexcept
        {
            return m_phase;
        }

        inline const engine::game::Game& getGame() const noexcept
        {
            return m_game;
        }

        inline const std::optional<engine::core::Color>& getDrawOffer() const noexcept
        {
            return m_drawOffer;
        }

        inline const std::optional<engine::core::Color>& getWinner() const noexcept
        {
            return m_winner;
        }

        inline EndReason getEndReason() const noexcept
        {
            return m_endReason;
        }

        /**
         * @brief Check if a draw can currently be claimed.
         *
         * @return bool : whether threefold repetition or fifty moves rule applies
         */
        bool canClaimDraw() const noexcept;

        /*----------------------------------------*
         *                 CLOCK                  *
         *----------------------------------------*/

        inline const std::optional<TimeControl>& getTimeControl() const noexcept
        {
            return m_timeControl;
        }

        /**
         * @brief Get a player's time left (0 without a clock).
         *
         * @param [in] color : the player's color
         * @param [in] now   : current time
         * @return the time left, the running turn deducted
         */
        std::chrono::milliseconds getRemaining(engine::core::Color color, Clock::time_point now) const noexcept;

        /**
         * @brief End the game if the player to move ran out of time. The player loses, or draws if the
         * opponent can't checkmate (a lone king, or a king and a single minor piece).
         *
         * @param [in] now : current time
         * @return whether the game just ended on time
         */
        bool checkFlag(Clock::time_point now) noexcept;

        /*----------------------------------------*
         *                 ENGINE                 *
         *----------------------------------------*/

        /**
         * @brief Seat the engine (a game against the engine).
         *
         * @param [in] color : the engine's color
         * @param [in] level : the engine's level
         * @param [in] now   : current time, the clock starts with the game
         * @return nothing / error message if the seat is taken
         */
        std::expected<void, std::string> seatEngine(engine::core::Color color, EngineLevel level,
                                                    Clock::time_point now = Clock::now()) noexcept;

        /**
         * @brief Get the engine's color, if it plays in this room.
         */
        inline std::optional<engine::core::Color> getEngineColor() const noexcept
        {
            return this->getColorOf(ENGINE_TOKEN);
        }

        /**
         * @brief Get the engine's level, if it plays in this room.
         */
        inline std::optional<EngineLevel> getEngineLevel() const noexcept
        {
            return m_engineLevel;
        }

        /**
         * @brief Whether the engine must play now : the game is running, and it is its turn.
         */
        inline bool isEngineToMove() const noexcept
        {
            return m_phase == RoomPhase::PLAYING && this->getEngineColor() == m_game.m_state.m_sideToMove;
        }

      private:
        /**
         * @brief Check that the game is running and that the token belongs to a seated player.
         *
         * @param [in] token : the player's session token
         * @return the player's color / error message
         */
        std::expected<engine::core::Color, std::string> checkPlayer(const std::string& token) const noexcept;

        /**
         * @brief End the game.
         *
         * @param [in] winner : the winning color, or nothing for a draw
         * @param [in] reason : why the game ended
         */
        void finish(std::optional<engine::core::Color> winner, EndReason reason) noexcept;

        std::string m_code;                                                          // Invitation code
        RoomPhase m_phase = RoomPhase::WAITING;                                      // Current phase
        engine::game::Game m_game;                                                   // The game
        std::array<std::optional<std::string>, engine::core::N_COLORS> m_seats;      // Players' tokens
        std::set<std::string> m_spectators;                                          // Spectators' tokens
        std::optional<engine::core::Color> m_drawOffer;                              // Color offering a draw
        std::optional<engine::core::Color> m_winner;                                 // Winner, nothing on a draw
        EndReason m_endReason = EndReason::NONE;                                     // Why the game ended
        std::optional<EngineLevel> m_engineLevel;                                    // Engine's level, if it plays
        std::optional<TimeControl> m_timeControl;                                    // Time control, if any
        std::array<std::chrono::milliseconds, engine::core::N_COLORS> m_remaining{}; // Time left at the turn start
        Clock::time_point m_turnStart;                                               // Start of the running turn
    };

    /**
     * @brief Get the protocol name of a room phase.
     */
    std::string_view toString(RoomPhase phase) noexcept;

    /**
     * @brief Get the protocol name of an end reason.
     */
    std::string_view toString(EndReason reason) noexcept;

    /**
     * @brief Get the protocol name of a color ("white" / "black").
     */
    std::string_view colorToString(engine::core::Color color) noexcept;

} // namespace server::core

#endif // ROOM_H_
