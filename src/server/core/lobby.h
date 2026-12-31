/**
 * @file      lobby.h
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Lobby : players' sessions, rooms and the JSON protocol, independently from the network.
 */

#ifndef LOBBY_H_
#define LOBBY_H_

#include <chrono>
#include <cstdint>
#include <expected>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/core/room.h"

namespace server::core
{
    using ConnectionId = std::uint64_t;

    /**
     * @struct Outgoing
     * @brief A message to send to a connection.
     */
    struct Outgoing
    {
        ConnectionId connection; // Recipient
        std::string payload;     // JSON message
    };

    /**
     * @struct EngineRequest
     * @brief The engine must play a move in a room : to be searched away from the network thread.
     */
    struct EngineRequest
    {
        std::string code;                    // Room's code
        std::uint64_t id;                    // Request id : the answer is ignored if the room moved on meanwhile
        engine::game::Game game;             // Copy of the game, the engine to move
        EngineLevel level;                   // Engine's level
        std::chrono::milliseconds budget{0}; // Most time the move may take, thinking delay included (0 : no clock)
    };

    /**
     * @class Lobby
     * @brief Handles the players' sessions and rooms, and implements the JSON protocol.
     *
     * @details
     * The lobby knows nothing about the network : it receives text messages from connection ids,
     * and returns the messages to send. It is not thread-safe : every call must be made from
     * the same thread (or strand).
     *
     * Every message is a JSON object with a "type" field. A connection must first send
     * {"type": "hello"} to get (or restore, with a previous token) its session.
     *
     * Client -> server :
     * - hello       : {"token"?: string, "name"?: string}
     * - create_room : {"color"?: "white" | "black" | "random", "opponent"?: "human" | "ai",
     *                  "level"?: "easy" | "medium" | "hard" | "max"}
     * - join_room   : {"code": string, "as"?: "player" | "spectator"}
     * - leave_room, resign, offer_draw, accept_draw, decline_draw, claim_draw : {}
     * - move        : {"uci": string}
     *
     * Server -> client :
     * - welcome     : {"token": string, "name": string}
     * - room_joined : {"code": string, "role": "white" | "black" | "spectator"}
     * - room_left   : {}
     * - state       : {"room": {...}}, sent to every connected participant after each change
     * - error       : {"message": string}
     *
     * Games against the engine : when the engine must play, the lobby records an EngineRequest, to be taken
     * with takeEngineRequests() and searched elsewhere. The answer comes back through onEngineMove().
     */
    class Lobby
    {
      public:
        // Time after which an inactive room / disconnected player is removed
        static constexpr std::chrono::minutes INACTIVITY_TIMEOUT{10};

        static constexpr std::size_t MAX_NAME_SIZE = 24;    // Maximum player name size (bytes)
        static constexpr std::size_t CODE_SIZE = 6;         // Room code size
        static constexpr std::size_t MAX_ENGINE_GAMES = 32; // Running games against the engine, at most

        /**
         * @brief Default constructor.
         */
        Lobby() = default;

        /**
         * @brief Default destructor.
         */
        ~Lobby() noexcept = default;

        /**
         * @brief Handle a message received from a connection.
         *
         * @param [in] connection : the sender
         * @param [in] text       : the received message
         * @param [in] now        : current time
         * @return std::vector<Outgoing> : the messages to send
         */
        std::vector<Outgoing> onMessage(ConnectionId connection, std::string_view text,
                                        Clock::time_point now = Clock::now());

        /**
         * @brief Handle a closed connection : its player stays in its room, and can reconnect with its token.
         *
         * @param [in] connection : the closed connection
         * @param [in] now        : current time
         * @return std::vector<Outgoing> : the messages to send
         */
        std::vector<Outgoing> onDisconnect(ConnectionId connection, Clock::time_point now = Clock::now());

        /**
         * @brief Remove the rooms without any connected participant, and the disconnected players
         * without room, inactive for more than INACTIVITY_TIMEOUT.
         *
         * @param [in] now : current time
         * @return std::size_t : number of removed rooms
         */
        std::size_t purge(Clock::time_point now);

        /**
         * @brief End the games whose player to move ran out of time.
         *
         * @param [in] now : current time
         * @return std::vector<Outgoing> : the messages to send
         */
        std::vector<Outgoing> checkClocks(Clock::time_point now);

        /**
         * @brief Take the engine's moves to search (each request is given once).
         *
         * @return std::vector<EngineRequest> : the requests made since the last call
         */
        std::vector<EngineRequest> takeEngineRequests();

        /**
         * @brief Play the engine's move found for a request.
         * Ignored if the request is outdated (resignation, removed room...).
         *
         * @param [in] code : the room's code
         * @param [in] id   : the request's id
         * @param [in] uci  : the move found (nothing if the engine had no move)
         * @param [in] now  : current time
         * @return std::vector<Outgoing> : the messages to send
         */
        std::vector<Outgoing> onEngineMove(const std::string& code, std::uint64_t id, std::optional<std::string> uci,
                                           Clock::time_point now = Clock::now());

        inline std::size_t getRoomsCount() const noexcept
        {
            return m_rooms.size();
        }

        inline std::size_t getPlayersCount() const noexcept
        {
            return m_players.size();
        }

      private:
        /**
         * @struct Player
         * @brief A player's session.
         */
        struct Player
        {
            std::string token;                      // Secret session token
            std::string name;                       // Displayed name
            std::optional<ConnectionId> connection; // Current connection, if connected
            std::optional<std::string> roomCode;    // Current room, if any
            Clock::time_point lastSeen;             // Last activity
        };

        /**
         * @struct RoomEntry
         * @brief A room and its last activity.
         */
        struct RoomEntry
        {
            Room room;                       // The room
            Clock::time_point lastActivity;  // Last activity
            std::uint64_t engineRequest = 0; // Engine's request being searched (0 : none)
        };

        // Context of the message being handled
        struct Context
        {
            ConnectionId connection;       // Sender
            Player* player;                // Sender's session (nullptr before hello)
            const nlohmann::json& message; // Received message
            Clock::time_point now;         // Current time
            std::vector<Outgoing>& out;    // Messages to send
        };

        /*----------------------------------------*
         *                HANDLERS                *
         *----------------------------------------*/

        void handleHello(Context& ctx);
        void handleCreateRoom(Context& ctx);
        void handleJoinRoom(Context& ctx);
        void handleLeaveRoom(Context& ctx);
        void handleRoomAction(Context& ctx, std::string_view type);

        /*----------------------------------------*
         *                HELPERS                 *
         *----------------------------------------*/

        /**
         * @brief Refuse the handled message : log it and answer an error to its sender.
         *
         * @param [in, out] ctx     : context of the handled message
         * @param [in]      message : the error message
         */
        void reject(Context& ctx, std::string_view message) const;

        /**
         * @brief Remove a player from its current room (spectator, waiting seat or finished game).
         *
         * @param [in, out] player : the player
         * @param [in]      now    : current time
         * @param [out]     out    : messages to send
         * @return nothing / error message if the player is playing a running game
         */
        std::expected<void, std::string> leaveRoom(Player& player, Clock::time_point now, std::vector<Outgoing>& out);

        /**
         * @brief Get a player's current room.
         *
         * @param [in] player : the player
         * @return RoomEntry* : the room, or nullptr if the player has no room
         */
        RoomEntry* findRoomOf(const Player& player) noexcept;

        /**
         * @brief Get a room's participants tokens (seated players and spectators).
         */
        std::vector<std::string> getParticipants(const Room& room) const;

        /**
         * @brief Send a room's state to each of its connected participants.
         */
        void broadcastState(const Room& room, Clock::time_point now, std::vector<Outgoing>& out) const;

        /**
         * @brief Build the JSON state of a room.
         */
        nlohmann::json buildState(const Room& room, Clock::time_point now) const;

        /**
         * @brief Build the "room_joined" message of a participant.
         */
        std::string buildRoomJoined(const Room& room, const std::string& token) const;

        /**
         * @brief Build an "error" message.
         */
        static std::string buildError(std::string_view message);

        /**
         * @brief Generate a random room code, not used by any room.
         */
        /**
         * @brief Request the engine's move if it must play in a room (and no request is pending).
         */
        void scheduleEngine(RoomEntry& entry, Clock::time_point now);

        /**
         * @brief Count the running games against the engine.
         */
        std::size_t countEngineGames() const noexcept;

        std::string generateCode() const;

        /**
         * @brief Generate a random session token (128 bits, hexadecimal).
         */
        static std::string generateToken();

        /**
         * @brief Validate a player name.
         *
         * @param [in] name : the requested name
         * @return the trimmed name / error message if invalid
         */
        static std::expected<std::string, std::string> validateName(std::string_view name);

        std::unordered_map<ConnectionId, std::string> m_connections; // Connection -> player token
        std::unordered_map<std::string, Player> m_players;           // Token -> player
        std::unordered_map<std::string, RoomEntry> m_rooms;          // Code -> room
        std::vector<EngineRequest> m_engineRequests;                 // Engine's moves to search
        std::uint64_t m_nextEngineRequest = 1;                       // Next request id
    };

} // namespace server::core

#endif // LOBBY_H_
