/**
 * @file      lobby.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Lobby class implementation.
 */

#include "server/core/lobby.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <random>

#include "logging/logging.h"

namespace server::core
{
    using engine::core::Color;
    using nlohmann::json;

    namespace
    {
        // Room codes alphabet, without ambiguous characters (0/O, 1/I/L)
        constexpr std::string_view CODE_ALPHABET = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";

        /**
         * @brief Get a string field of a JSON object.
         *
         * @param [in] object : the JSON object
         * @param [in] key    : the field's name
         * @return std::optional<std::string> : the field's value, or nothing if absent or not a string
         */
        std::optional<std::string> getString(const json& object, std::string_view key)
        {
            auto it = object.find(key);

            if (it == object.end() || !it->is_string())
            {
                return std::nullopt;
            }

            return it->get<std::string>();
        }
    } // namespace

    std::vector<Outgoing> Lobby::onMessage(ConnectionId connection, std::string_view text, Clock::time_point now)
    {
        std::vector<Outgoing> out;

        json message = json::parse(text, nullptr, false);
        if (message.is_discarded() || !message.is_object())
        {
            SERVER_LOG_DEBUG("Connection {}: invalid JSON message", connection);
            out.push_back({connection, buildError("Invalid message: expected a JSON object")});
            return out;
        }

        std::optional<std::string> type = getString(message, "type");
        if (!type)
        {
            SERVER_LOG_DEBUG("Connection {}: message without type", connection);
            out.push_back({connection, buildError("Invalid message: missing \"type\"")});
            return out;
        }

        // Find the sender's session
        Player* player = nullptr;
        if (auto it = m_connections.find(connection); it != m_connections.end())
        {
            player = &m_players.at(it->second);
            player->lastSeen = now;
        }

        Context ctx{connection, player, message, now, out};

        if (type.value() == "hello")
        {
            this->handleHello(ctx);
            return out;
        }

        if (player == nullptr)
        {
            SERVER_LOG_DEBUG("Connection {}: \"{}\" refused before hello", connection, type.value());
            out.push_back({connection, buildError("Send \"hello\" first")});
            return out;
        }

        if (type.value() == "create_room")
        {
            this->handleCreateRoom(ctx);
        }
        else if (type.value() == "join_room")
        {
            this->handleJoinRoom(ctx);
        }
        else if (type.value() == "leave_room")
        {
            this->handleLeaveRoom(ctx);
        }
        else if (type.value() == "move" || type.value() == "resign" || type.value() == "offer_draw" ||
                 type.value() == "accept_draw" || type.value() == "decline_draw" || type.value() == "claim_draw")
        {
            this->handleRoomAction(ctx, type.value());
        }
        else
        {
            this->reject(ctx, std::format("Unknown message type: {}", type.value()));
        }

        return out;
    }

    std::vector<Outgoing> Lobby::onDisconnect(ConnectionId connection, Clock::time_point now)
    {
        std::vector<Outgoing> out;

        auto it = m_connections.find(connection);
        if (it == m_connections.end())
        {
            return out;
        }

        Player& player = m_players.at(it->second);
        m_connections.erase(it);

        player.connection.reset();
        player.lastSeen = now;

        SERVER_LOG_INFO("Player {} disconnected (connection {})", player.name, connection);

        if (RoomEntry* entry = this->findRoomOf(player))
        {
            entry->lastActivity = now;
            this->broadcastState(entry->room, now, out);
        }

        return out;
    }

    std::size_t Lobby::purge(Clock::time_point now)
    {
        std::size_t removed = 0;

        for (auto it = m_rooms.begin(); it != m_rooms.end();)
        {
            const Room& room = it->second.room;
            std::vector<std::string> participants = this->getParticipants(room);

            bool connected = std::ranges::any_of(
                participants, [this](const std::string& token) { return m_players.at(token).connection.has_value(); });

            if (connected || now - it->second.lastActivity < INACTIVITY_TIMEOUT)
            {
                ++it;
                continue;
            }

            for (const std::string& token : participants)
            {
                Player& player = m_players.at(token);
                if (player.roomCode == room.getCode())
                {
                    player.roomCode.reset();
                }
            }

            SERVER_LOG_INFO("Room {} removed after inactivity", room.getCode());

            it = m_rooms.erase(it);
            removed++;
        }

        std::erase_if(m_players, [now](const auto& pair) {
            const Player& player = pair.second;
            return !player.connection.has_value() && !player.roomCode.has_value() &&
                   now - player.lastSeen >= INACTIVITY_TIMEOUT;
        });

        return removed;
    }

    std::vector<Outgoing> Lobby::checkClocks(Clock::time_point now)
    {
        std::vector<Outgoing> out;

        for (auto& [code, entry] : m_rooms)
        {
            if (entry.room.checkFlag(now))
            {
                entry.lastActivity = now;
                this->broadcastState(entry.room, now, out);
            }
        }

        return out;
    }

    std::vector<EngineRequest> Lobby::takeEngineRequests()
    {
        return std::exchange(m_engineRequests, {});
    }

    std::vector<Outgoing> Lobby::onEngineMove(const std::string& code, std::uint64_t id, std::optional<std::string> uci,
                                              Clock::time_point now)
    {
        std::vector<Outgoing> out;

        auto it = m_rooms.find(code);
        if (it == m_rooms.end() || it->second.engineRequest != id)
        {
            SERVER_LOG_DEBUG("Room {}: outdated engine move {} ignored", code, id);
            return out;
        }

        RoomEntry& entry = it->second;
        entry.engineRequest = 0;

        if (entry.room.checkFlag(now))
        {
            this->broadcastState(entry.room, now, out);
            return out;
        }

        if (!entry.room.isEngineToMove())
        {
            return out;
        }

        if (!uci.has_value())
        {
            SERVER_LOG_ERROR("Room {}: the engine found no move", code);
            return out;
        }

        std::expected<void, std::string> played = entry.room.playMove(ENGINE_TOKEN, uci.value(), now);
        if (!played)
        {
            SERVER_LOG_ERROR("Room {}: the engine's move {} was refused: {}", code, uci.value(), played.error());
            return out;
        }

        entry.lastActivity = now;
        this->broadcastState(entry.room, now, out);
        this->scheduleEngine(entry, now);

        return out;
    }

    /*----------------------------------------*
     *                HANDLERS                *
     *----------------------------------------*/

    void Lobby::handleHello(Context& ctx)
    {
        // Validate the name first, so an invalid hello changes nothing
        std::optional<std::string> name;
        if (std::optional<std::string> requested = getString(ctx.message, "name"))
        {
            std::expected<std::string, std::string> valid = validateName(requested.value());
            if (!valid)
            {
                this->reject(ctx, valid.error());
                return;
            }

            name = valid.value();
        }

        // Unbind this connection from its previous session, if any
        if (ctx.player != nullptr)
        {
            ctx.player->connection.reset();
            m_connections.erase(ctx.connection);
        }

        // Restore the session of a known token, or create a new one
        std::optional<std::string> token = getString(ctx.message, "token");
        Player* player = nullptr;
        const bool resumed = token.has_value() && m_players.contains(token.value());

        if (resumed)
        {
            player = &m_players.at(token.value());

            // The session was used by another connection : that connection loses it
            if (player->connection.has_value())
            {
                SERVER_LOG_INFO("Player {}: session taken over by connection {} (was connection {})", player->name,
                                ctx.connection, player->connection.value());

                m_connections.erase(player->connection.value());
                ctx.out.push_back({player->connection.value(), buildError("Session resumed from another connection")});
            }
        }
        else
        {
            std::string newToken = generateToken();
            player = &m_players[newToken];
            player->token = newToken;
            player->name = "Anonymous";
        }

        if (name.has_value())
        {
            player->name = name.value();
        }

        player->connection = ctx.connection;
        player->lastSeen = ctx.now;
        m_connections[ctx.connection] = player->token;

        SERVER_LOG_INFO("Player {} {} (connection {})", player->name, resumed ? "reconnected" : "connected",
                        ctx.connection);

        ctx.out.push_back({
            ctx.connection, json{{"type", "welcome"}, {"token", player->token}, {"name", player->name}}
             .dump()
        });

        // Back in its room
        if (RoomEntry* entry = this->findRoomOf(*player))
        {
            entry->lastActivity = ctx.now;
            ctx.out.push_back({ctx.connection, this->buildRoomJoined(entry->room, player->token)});
            this->broadcastState(entry->room, ctx.now, ctx.out);
        }
    }

    void Lobby::handleCreateRoom(Context& ctx)
    {
        Player& player = *ctx.player;

        std::string opponent = getString(ctx.message, "opponent").value_or("human");
        if (opponent != "human" && opponent != "ai")
        {
            this->reject(ctx, std::format("Invalid opponent: {}", opponent));
            return;
        }

        const bool againstEngine = opponent == "ai";
        std::optional<EngineLevel> level;
        if (againstEngine)
        {
            std::string levelStr = getString(ctx.message, "level").value_or("medium");
            level = parseEngineLevel(levelStr);
            if (!level)
            {
                this->reject(ctx, std::format("Invalid level: {}", levelStr));
                return;
            }

            if (this->countEngineGames() >= MAX_ENGINE_GAMES)
            {
                this->reject(ctx, "The engine is busy: too many games against it, try again later");
                return;
            }
        }

        std::string colorStr = getString(ctx.message, "color").value_or("random");
        Color color;

        if (colorStr == "white")
        {
            color = Color::WHITE;
        }
        else if (colorStr == "black")
        {
            color = Color::BLACK;
        }
        else if (colorStr == "random")
        {
            std::random_device rd;
            color = (rd() & 1U) ? Color::WHITE : Color::BLACK;
        }
        else
        {
            this->reject(ctx, std::format("Invalid color: {}", colorStr));
            return;
        }

        std::string timeStr = getString(ctx.message, "time").value_or("none");
        std::optional<TimeControl> timeControl = parseTimeControl(timeStr);
        if (!timeControl.has_value() && timeStr != "none")
        {
            this->reject(ctx, std::format("Invalid time control: {}", timeStr));
            return;
        }

        if (std::expected<void, std::string> left = this->leaveRoom(player, ctx.now, ctx.out); !left)
        {
            this->reject(ctx, left.error());
            return;
        }

        std::string code = this->generateCode();
        RoomEntry& entry = m_rooms
                               .emplace(code,
                                        RoomEntry{
                                            Room{code, timeControl},
                                            ctx.now
        })
                               .first->second;

        // A new room always has free seats
        [[maybe_unused]] auto seated = entry.room.takeSeat(player.token, color, ctx.now);
        player.roomCode = code;

        if (againstEngine)
        {
            [[maybe_unused]] auto engineSeated =
                entry.room.seatEngine(color == Color::WHITE ? Color::BLACK : Color::WHITE, level.value(), ctx.now);

            SERVER_LOG_INFO("Player {} created room {} against the engine ({}), game started", player.name, code,
                            toString(level.value()));
        }
        else
        {
            SERVER_LOG_INFO("Player {} created room {}", player.name, code);
        }

        ctx.out.push_back({ctx.connection, this->buildRoomJoined(entry.room, player.token)});
        this->broadcastState(entry.room, ctx.now, ctx.out);
        this->scheduleEngine(entry, ctx.now);
    }

    void Lobby::handleJoinRoom(Context& ctx)
    {
        Player& player = *ctx.player;

        std::optional<std::string> code = getString(ctx.message, "code");
        if (!code)
        {
            this->reject(ctx, "Missing room code");
            return;
        }

        // Codes are case insensitive
        std::ranges::transform(code.value(), code.value().begin(), [](unsigned char c) { return std::toupper(c); });

        std::string as = getString(ctx.message, "as").value_or("player");
        if (as != "player" && as != "spectator")
        {
            this->reject(ctx, std::format("Invalid role: {}", as));
            return;
        }

        auto it = m_rooms.find(code.value());
        if (it == m_rooms.end())
        {
            this->reject(ctx, std::format("Room not found: {}", code.value()));
            return;
        }

        Room& room = it->second.room;

        // Already in this room with this role : just send it again
        const bool seated = room.getColorOf(player.token).has_value();
        const bool spectating = room.getSpectators().contains(player.token);

        if (player.roomCode == room.getCode() && (seated || (spectating && as == "spectator")))
        {
            ctx.out.push_back({ctx.connection, this->buildRoomJoined(room, player.token)});
            ctx.out.push_back({
                ctx.connection, json{{"type", "state"}, {"room", this->buildState(room, ctx.now)}}
                 .dump()
            });
            return;
        }

        if (as == "player" && (room.getPhase() != RoomPhase::WAITING || !room.getFreeSeat().has_value()))
        {
            this->reject(ctx, "The game has already started, join as a spectator");
            return;
        }

        if (std::expected<void, std::string> left = this->leaveRoom(player, ctx.now, ctx.out); !left)
        {
            this->reject(ctx, left.error());
            return;
        }

        // The room still exists : leaving another room can't remove this one, which has a seated player
        std::expected<void, std::string> joined = as == "player"
                                                    ? room.takeSeat(player.token, room.getFreeSeat().value(), ctx.now)
                                                    : room.addSpectator(player.token);

        if (!joined)
        {
            this->reject(ctx, joined.error());
            return;
        }

        player.roomCode = room.getCode();
        it->second.lastActivity = ctx.now;

        SERVER_LOG_INFO("Player {} joined room {} as {}", player.name, room.getCode(), as);

        if (room.getPhase() == RoomPhase::PLAYING && as == "player")
        {
            SERVER_LOG_INFO("Room {}: game started, {} (white) vs {} (black)", room.getCode(),
                            m_players.at(room.getSeat(Color::WHITE).value()).name,
                            m_players.at(room.getSeat(Color::BLACK).value()).name);
        }

        ctx.out.push_back({ctx.connection, this->buildRoomJoined(room, player.token)});
        this->broadcastState(room, ctx.now, ctx.out);
    }

    void Lobby::handleLeaveRoom(Context& ctx)
    {
        if (!ctx.player->roomCode.has_value())
        {
            this->reject(ctx, "You are not in a room");
            return;
        }

        if (std::expected<void, std::string> left = this->leaveRoom(*ctx.player, ctx.now, ctx.out); !left)
        {
            this->reject(ctx, left.error());
            return;
        }

        ctx.out.push_back({ctx.connection, json{{"type", "room_left"}}.dump()});
    }

    void Lobby::handleRoomAction(Context& ctx, std::string_view type)
    {
        Player& player = *ctx.player;

        RoomEntry* entry = this->findRoomOf(player);
        if (entry == nullptr)
        {
            this->reject(ctx, "You are not in a room");
            return;
        }

        Room& room = entry->room;

        // The time ran out before this action : the game is over
        if (room.checkFlag(ctx.now))
        {
            this->broadcastState(room, ctx.now, ctx.out);
            return;
        }

        std::expected<void, std::string> result;

        if (type == "move")
        {
            std::optional<std::string> uci = getString(ctx.message, "uci");
            if (!uci)
            {
                this->reject(ctx, "Missing move (\"uci\")");
                return;
            }

            result = room.playMove(player.token, uci.value(), ctx.now);
        }
        else if (type == "resign")
        {
            result = room.resign(player.token);
        }
        else if (type == "offer_draw")
        {
            result = room.offerDraw(player.token);
        }
        else if (type == "accept_draw")
        {
            result = room.acceptDraw(player.token);
        }
        else if (type == "decline_draw")
        {
            result = room.declineDraw(player.token);
        }
        else // claim_draw
        {
            result = room.claimDraw(player.token);
        }

        if (!result)
        {
            this->reject(ctx, result.error());
            return;
        }

        entry->lastActivity = ctx.now;
        this->broadcastState(room, ctx.now, ctx.out);
        this->scheduleEngine(*entry, ctx.now);
    }

    /*----------------------------------------*
     *                HELPERS                 *
     *----------------------------------------*/

    void Lobby::reject(Context& ctx, std::string_view message) const
    {
        SERVER_LOG_DEBUG("Player {} (connection {}): \"{}\" refused: {}", ctx.player ? ctx.player->name : "?",
                         ctx.connection, ctx.message.value("type", ""), message);

        ctx.out.push_back({ctx.connection, buildError(message)});
    }

    std::expected<void, std::string> Lobby::leaveRoom(Player& player, Clock::time_point now, std::vector<Outgoing>& out)
    {
        auto it = player.roomCode.has_value() ? m_rooms.find(player.roomCode.value()) : m_rooms.end();
        if (it == m_rooms.end())
        {
            player.roomCode.reset();
            return std::expected<void, std::string>{};
        }

        Room& room = it->second.room;

        if (room.getColorOf(player.token).has_value())
        {
            if (room.getPhase() == RoomPhase::PLAYING)
            {
                return std::unexpected("Your game is not over: resign first");
            }

            // Free the seat of a game that didn't start (a finished game keeps its players)
            if (room.getPhase() == RoomPhase::WAITING)
            {
                [[maybe_unused]] auto released = room.releaseSeat(player.token);
            }
        }
        else
        {
            room.removeSpectator(player.token);
        }

        player.roomCode.reset();
        it->second.lastActivity = now;

        SERVER_LOG_INFO("Player {} left room {}", player.name, room.getCode());

        // Remove a waiting room without players
        if (room.getPhase() == RoomPhase::WAITING && !room.getSeat(Color::WHITE).has_value() &&
            !room.getSeat(Color::BLACK).has_value())
        {
            for (const std::string& token : room.getSpectators())
            {
                Player& spectator = m_players.at(token);
                spectator.roomCode.reset();

                if (spectator.connection.has_value())
                {
                    out.push_back({spectator.connection.value(), json{{"type", "room_left"}}.dump()});
                }
            }

            SERVER_LOG_INFO("Room {} removed: no player left", room.getCode());
            m_rooms.erase(it);
            return std::expected<void, std::string>{};
        }

        this->broadcastState(room, now, out);
        return std::expected<void, std::string>{};
    }

    Lobby::RoomEntry* Lobby::findRoomOf(const Player& player) noexcept
    {
        if (!player.roomCode.has_value())
        {
            return nullptr;
        }

        auto it = m_rooms.find(player.roomCode.value());
        return it == m_rooms.end() ? nullptr : &it->second;
    }

    std::vector<std::string> Lobby::getParticipants(const Room& room) const
    {
        std::vector<std::string> participants;

        for (Color color : {Color::WHITE, Color::BLACK})
        {
            const std::optional<std::string>& seat = room.getSeat(color);

            // Players of a finished game may have left the room
            if (seat.has_value() && m_players.contains(seat.value()) &&
                m_players.at(seat.value()).roomCode == room.getCode())
            {
                participants.push_back(seat.value());
            }
        }

        for (const std::string& token : room.getSpectators())
        {
            participants.push_back(token);
        }

        return participants;
    }

    void Lobby::broadcastState(const Room& room, Clock::time_point now, std::vector<Outgoing>& out) const
    {
        std::string payload =
            json{
                {"type", "state"},
                {"room", this->buildState(room, now)}
        }
                .dump();

        for (const std::string& token : this->getParticipants(room))
        {
            const Player& player = m_players.at(token);

            if (player.connection.has_value())
            {
                out.push_back({player.connection.value(), payload});
            }
        }
    }

    json Lobby::buildState(const Room& room, Clock::time_point now) const
    {
        const engine::game::Game& game = room.getGame();

        json players = json::object();
        for (Color color : {Color::WHITE, Color::BLACK})
        {
            const std::optional<std::string>& seat = room.getSeat(color);
            std::string key{colorToString(color)};

            if (seat == ENGINE_TOKEN && room.getEngineLevel().has_value())
            {
                const EngineLevel level = room.getEngineLevel().value();
                players[key] = {
                    {"name",      engineName(level)},
                    {"connected", true             },
                    {"ai",        true             },
                    {"level",     toString(level)  }
                };
                continue;
            }

            if (!seat.has_value() || !m_players.contains(seat.value()))
            {
                players[key] = nullptr;
                continue;
            }

            const Player& player = m_players.at(seat.value());
            players[key] = {
                {"name",      player.name                                                       },
                {"connected", player.connection.has_value() && player.roomCode == room.getCode()},
                {"ai",        false                                                             }
            };
        }

        json moves = json::array();
        for (const engine::game::Move& move : game.getHistory())
        {
            moves.push_back(move.toUci());
        }

        json legalMoves = json::array();
        if (room.getPhase() == RoomPhase::PLAYING)
        {
            for (const engine::game::Move& move : game.m_moveList)
            {
                legalMoves.push_back(move.toUci());
            }
        }

        json result = nullptr;
        if (room.getPhase() == RoomPhase::FINISHED)
        {
            result = {
                {"winner", room.getWinner().has_value() ? json(colorToString(room.getWinner().value())) : json()},
                {"reason", toString(room.getEndReason())                                                        }
            };
        }

        json clock = nullptr;
        if (const std::optional<TimeControl>& timeControl = room.getTimeControl())
        {
            clock = {
                {"white", room.getRemaining(Color::WHITE, now).count()},
                {"black", room.getRemaining(Color::BLACK, now).count()},
                {"increment", timeControl->increment.count()},
                {"control",
                 std::format("{}+{}", std::chrono::duration_cast<std::chrono::minutes>(timeControl->initial).count(),
                 std::chrono::duration_cast<std::chrono::seconds>(timeControl->increment).count())}
            };
        }

        return {
            {"code",         room.getCode()                                                                             },
            {"phase",        toString(room.getPhase())                                                                  },
            {"startFen",     game.getStartFen()                                                                         },
            {"fen",          game.toFen()                                                                               },
            {"moves",        moves                                                                                      },
            {"sideToMove",   colorToString(game.m_state.m_sideToMove)                                                   },
            {"check",        game.m_state.m_isChecked                                                                   },
            {"legalMoves",   legalMoves                                                                                 },
            {"players",      players                                                                                    },
            {"spectators",   room.getSpectators().size()                                                                },
            {"drawOffer",    room.getDrawOffer().has_value() ? json(colorToString(room.getDrawOffer().value())) : json()},
            {"canClaimDraw", room.canClaimDraw()                                                                        },
            {"result",       result                                                                                     },
            {"clock",        clock                                                                                      },
        };
    }

    std::string Lobby::buildRoomJoined(const Room& room, const std::string& token) const
    {
        std::optional<Color> color = room.getColorOf(token);
        std::string role = color.has_value() ? std::string{colorToString(color.value())} : "spectator";

        return json{
            {"type", "room_joined" },
            {"code", room.getCode()},
            {"role", role          }
        }
            .dump();
    }

    std::string Lobby::buildError(std::string_view message)
    {
        return json{
            {"type",    "error"},
            {"message", message}
        }
            .dump();
    }

    void Lobby::scheduleEngine(RoomEntry& entry, Clock::time_point now)
    {
        if (entry.engineRequest != 0 || !entry.room.isEngineToMove())
        {
            return;
        }

        const Room& room = entry.room;
        const EngineLevel level = room.getEngineLevel().value();

        // A share of the time left : the engine never runs out of time (Max plays faster, it doesn't wait)
        std::chrono::milliseconds budget{0};
        if (const std::optional<TimeControl>& timeControl = room.getTimeControl())
        {
            const std::chrono::milliseconds remaining = room.getRemaining(room.getEngineColor().value(), now);
            budget = remaining / (level == EngineLevel::MAX ? 20 : 30) + timeControl->increment / 2;
            budget = std::max(budget, std::chrono::milliseconds{1});
        }

        entry.engineRequest = m_nextEngineRequest++;
        m_engineRequests.push_back({room.getCode(), entry.engineRequest, room.getGame(), level, budget});

        SERVER_LOG_DEBUG("Room {}: engine move requested ({})", entry.room.getCode(), entry.engineRequest);
    }

    std::size_t Lobby::countEngineGames() const noexcept
    {
        return static_cast<std::size_t>(std::ranges::count_if(m_rooms, [](const auto& pair) {
            const Room& room = pair.second.room;
            return room.getEngineLevel().has_value() && room.getPhase() == RoomPhase::PLAYING;
        }));
    }

    std::string Lobby::generateCode() const
    {
        std::random_device rd;
        std::uniform_int_distribution<std::size_t> dist(0, CODE_ALPHABET.size() - 1);
        std::string code(CODE_SIZE, ' ');

        do
        {
            for (char& c : code)
            {
                c = CODE_ALPHABET[dist(rd)];
            }
        } while (m_rooms.contains(code));

        return code;
    }

    std::string Lobby::generateToken()
    {
        std::random_device rd;
        std::string token;
        token.reserve(32);

        for (int i = 0; i < 4; i++)
        {
            token += std::format("{:08x}", static_cast<uint32_t>(rd()));
        }

        return token;
    }

    std::expected<std::string, std::string> Lobby::validateName(std::string_view name)
    {
        // Trim spaces
        const auto first = name.find_first_not_of(' ');
        const auto last = name.find_last_not_of(' ');
        std::string_view trimmed = first == std::string_view::npos ? "" : name.substr(first, last - first + 1);

        if (trimmed.empty() || trimmed.size() > MAX_NAME_SIZE)
        {
            return std::unexpected(std::format("Invalid name: must contain 1 to {} characters", MAX_NAME_SIZE));
        }

        // Reject control characters
        if (std::ranges::any_of(trimmed, [](unsigned char c) { return c < 0x20 || c == 0x7F; }))
        {
            return std::unexpected("Invalid name: control characters are not allowed");
        }

        return std::string{trimmed};
    }

} // namespace server::core
