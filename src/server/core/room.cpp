/**
 * @file      room.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Room class implementation.
 */

#include "server/core/room.h"

#include <algorithm>
#include <bit>
#include <format>

#include "logging/logging.h"
#include "utils/enums_to_string.h"

namespace server::core
{
    using engine::core::Color;
    using engine::core::GameStatus;

    namespace
    {
        /**
         * @brief Get the opponent's color.
         */
        inline Color opponentOf(Color color) noexcept
        {
            return color == Color::WHITE ? Color::BLACK : Color::WHITE;
        }
    } // namespace

    bool canCheckmate(const engine::game::Game& game, Color color) noexcept
    {
        using engine::core::Piece;
        const auto& bb = game.m_state.m_piecesBB[color];
        return (bb[Piece::PAWN].m_data | bb[Piece::ROOK].m_data | bb[Piece::QUEEN].m_data) != 0ULL ||
               std::popcount(bb[Piece::KNIGHT].m_data | bb[Piece::BISHOP].m_data) >= 2;
    }

    std::optional<TimeControl> parseTimeControl(std::string_view text) noexcept
    {
        using namespace std::chrono_literals;
        if (text == "3+2")
            return TimeControl{3min, 2s};
        if (text == "5+3")
            return TimeControl{5min, 3s};
        if (text == "10+5")
            return TimeControl{10min, 5s};
        if (text == "15+10")
            return TimeControl{15min, 10s};
        return std::nullopt;
    }

    Room::Room(std::string code, std::optional<TimeControl> timeControl) noexcept
        : m_code(std::move(code))
        , m_game{}
        , m_seats{}
        , m_timeControl(timeControl)
    {
        if (m_timeControl.has_value())
        {
            m_remaining.fill(m_timeControl->initial);
        }
    }

    std::expected<void, std::string> Room::takeSeat(const std::string& token, Color color,
                                                    Clock::time_point now) noexcept
    {
        if (m_phase != RoomPhase::WAITING)
        {
            return std::unexpected("The game has already started");
        }

        if (m_seats[color].has_value())
        {
            return std::unexpected(std::format("The {} seat is already taken", colorToString(color)));
        }

        if (this->getColorOf(token).has_value())
        {
            return std::unexpected("You are already seated in this room");
        }

        m_spectators.erase(token);
        m_seats[color] = token;

        if (m_seats[Color::WHITE].has_value() && m_seats[Color::BLACK].has_value())
        {
            m_phase = RoomPhase::PLAYING;
            m_turnStart = now;
        }

        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::releaseSeat(const std::string& token) noexcept
    {
        if (m_phase != RoomPhase::WAITING)
        {
            return std::unexpected("The game has already started");
        }

        std::optional<Color> color = this->getColorOf(token);
        if (!color)
        {
            return std::unexpected("You are not seated in this room");
        }

        m_seats[color.value()].reset();
        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::seatEngine(Color color, EngineLevel level, Clock::time_point now) noexcept
    {
        std::expected<void, std::string> seated = this->takeSeat(ENGINE_TOKEN, color, now);
        if (seated)
        {
            m_engineLevel = level;
        }
        return seated;
    }

    std::optional<Color> Room::getFreeSeat() const noexcept
    {
        for (Color color : {Color::WHITE, Color::BLACK})
        {
            if (!m_seats[color].has_value())
            {
                return color;
            }
        }

        return std::nullopt;
    }

    std::optional<Color> Room::getColorOf(const std::string& token) const noexcept
    {
        for (Color color : {Color::WHITE, Color::BLACK})
        {
            if (m_seats[color].has_value() && m_seats[color].value() == token)
            {
                return color;
            }
        }

        return std::nullopt;
    }

    const std::optional<std::string>& Room::getSeat(Color color) const noexcept
    {
        return m_seats[color];
    }

    std::expected<void, std::string> Room::addSpectator(const std::string& token) noexcept
    {
        if (this->getColorOf(token).has_value())
        {
            return std::unexpected("You are a player of this room");
        }

        m_spectators.insert(token);
        return std::expected<void, std::string>{};
    }

    bool Room::removeSpectator(const std::string& token) noexcept
    {
        return m_spectators.erase(token) > 0;
    }

    const std::set<std::string>& Room::getSpectators() const noexcept
    {
        return m_spectators;
    }

    std::expected<void, std::string> Room::playMove(const std::string& token, std::string_view uci,
                                                    Clock::time_point now) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        if (color.value() != m_game.m_state.m_sideToMove)
        {
            return std::unexpected("It is not your turn");
        }

        if (this->checkFlag(now))
        {
            return std::unexpected("Your time is up");
        }

        std::expected<void, std::string> played = m_game.playUciMove(uci);
        if (!played)
        {
            return std::unexpected(played.error());
        }

        m_drawOffer.reset();

        if (m_timeControl.has_value())
        {
            // The flag check above made sure the time spent is less than the time left
            m_remaining[color.value()] -= std::chrono::duration_cast<std::chrono::milliseconds>(now - m_turnStart);
            m_remaining[color.value()] += m_timeControl->increment;
            m_turnStart = now;
        }

        SERVER_LOG_DEBUG("Room {}: {} played {}", m_code, colorToString(color.value()), uci);

        switch (m_game.getStatus())
        {
        case GameStatus::ONGOING:
            break;
        case GameStatus::CHECKMATE:
            this->finish(color.value(), EndReason::CHECKMATE);
            break;
        case GameStatus::STALEMATE:
            this->finish(std::nullopt, EndReason::STALEMATE);
            break;
        case GameStatus::INSUFFICIENT_MATERIAL:
            this->finish(std::nullopt, EndReason::INSUFFICIENT_MATERIAL);
            break;
        case GameStatus::FIVEFOLD_REPETITION:
            this->finish(std::nullopt, EndReason::FIVEFOLD_REPETITION);
            break;
        case GameStatus::SEVENTY_FIVE_MOVES:
            this->finish(std::nullopt, EndReason::SEVENTY_FIVE_MOVES);
            break;
        default:
            SERVER_LOG_ERROR("Room {}: unexpected game status {}", m_code, utils::toString(m_game.getStatus()));
            break;
        }

        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::resign(const std::string& token) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        this->finish(opponentOf(color.value()), EndReason::RESIGNATION);
        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::offerDraw(const std::string& token) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        if (m_drawOffer == color.value())
        {
            return std::unexpected("You already offered a draw");
        }

        if (this->getEngineColor() == opponentOf(color.value()))
        {
            return std::unexpected("The engine doesn't accept draw offers");
        }

        // Both players want a draw
        if (m_drawOffer == opponentOf(color.value()))
        {
            this->finish(std::nullopt, EndReason::AGREEMENT);
            return std::expected<void, std::string>{};
        }

        m_drawOffer = color.value();
        SERVER_LOG_DEBUG("Room {}: {} offers a draw", m_code, colorToString(color.value()));
        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::acceptDraw(const std::string& token) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        if (m_drawOffer != opponentOf(color.value()))
        {
            return std::unexpected("Your opponent did not offer a draw");
        }

        this->finish(std::nullopt, EndReason::AGREEMENT);
        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::declineDraw(const std::string& token) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        if (m_drawOffer != opponentOf(color.value()))
        {
            return std::unexpected("Your opponent did not offer a draw");
        }

        m_drawOffer.reset();
        return std::expected<void, std::string>{};
    }

    std::expected<void, std::string> Room::claimDraw(const std::string& token) noexcept
    {
        std::expected<Color, std::string> color = this->checkPlayer(token);
        if (!color)
        {
            return std::unexpected(color.error());
        }

        if (m_game.isThreefoldRepetition())
        {
            this->finish(std::nullopt, EndReason::THREEFOLD_REPETITION);
        }
        else if (m_game.isFiftyMovesRule())
        {
            this->finish(std::nullopt, EndReason::FIFTY_MOVES);
        }
        else
        {
            return std::unexpected("No draw can be claimed");
        }

        return std::expected<void, std::string>{};
    }

    bool Room::canClaimDraw() const noexcept
    {
        return m_phase == RoomPhase::PLAYING && (m_game.isThreefoldRepetition() || m_game.isFiftyMovesRule());
    }

    std::chrono::milliseconds Room::getRemaining(Color color, Clock::time_point now) const noexcept
    {
        if (m_phase != RoomPhase::PLAYING || color != m_game.m_state.m_sideToMove)
        {
            return m_remaining[color];
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_turnStart);
        return std::max(m_remaining[color] - elapsed, std::chrono::milliseconds{0});
    }

    bool Room::checkFlag(Clock::time_point now) noexcept
    {
        const Color color = m_game.m_state.m_sideToMove;
        if (!m_timeControl.has_value() || m_phase != RoomPhase::PLAYING || this->getRemaining(color, now).count() > 0)
        {
            return false;
        }

        m_remaining[color] = std::chrono::milliseconds{0};
        const Color opponent = opponentOf(color);
        this->finish(canCheckmate(m_game, opponent) ? std::optional{opponent} : std::nullopt, EndReason::TIMEOUT);
        return true;
    }

    std::expected<Color, std::string> Room::checkPlayer(const std::string& token) const noexcept
    {
        std::optional<Color> color = this->getColorOf(token);
        if (!color)
        {
            return std::unexpected("You are not a player of this room");
        }

        if (m_phase == RoomPhase::WAITING)
        {
            return std::unexpected("The game has not started yet");
        }

        if (m_phase == RoomPhase::FINISHED)
        {
            return std::unexpected("The game is over");
        }

        return color.value();
    }

    void Room::finish(std::optional<Color> winner, EndReason reason) noexcept
    {
        m_phase = RoomPhase::FINISHED;
        m_winner = winner;
        m_endReason = reason;
        m_drawOffer.reset();

        SERVER_LOG_INFO("Room {}: game over ({}), winner: {}", m_code, toString(reason),
                        winner.has_value() ? colorToString(winner.value()) : "none");
    }

    std::string_view toString(RoomPhase phase) noexcept
    {
        switch (phase)
        {
        case RoomPhase::WAITING:
            return "waiting";
        case RoomPhase::PLAYING:
            return "playing";
        case RoomPhase::FINISHED:
            return "finished";
        }
        return "unknown";
    }

    std::string_view toString(EndReason reason) noexcept
    {
        switch (reason)
        {
        case EndReason::NONE:
            return "none";
        case EndReason::CHECKMATE:
            return "checkmate";
        case EndReason::STALEMATE:
            return "stalemate";
        case EndReason::INSUFFICIENT_MATERIAL:
            return "insufficient_material";
        case EndReason::FIVEFOLD_REPETITION:
            return "fivefold_repetition";
        case EndReason::SEVENTY_FIVE_MOVES:
            return "seventy_five_moves";
        case EndReason::THREEFOLD_REPETITION:
            return "threefold_repetition";
        case EndReason::FIFTY_MOVES:
            return "fifty_moves";
        case EndReason::RESIGNATION:
            return "resignation";
        case EndReason::AGREEMENT:
            return "agreement";
        case EndReason::TIMEOUT:
            return "timeout";
        }
        return "unknown";
    }

    std::string_view colorToString(Color color) noexcept
    {
        return color == Color::WHITE ? "white" : "black";
    }

} // namespace server::core
