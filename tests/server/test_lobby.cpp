/**
 * @file      test_lobby.cpp
 * @author    Thibault THOMAS
 * @copyright Copyright 2025 Better Chess Engine
 * @par       This project is released under the MIT License
 *
 * @brief Tests the Lobby class : sessions, rooms and the JSON protocol, without network.
 */

#include <format>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "server/core/lobby.h"

namespace test
{
    using namespace server::core;
    using nlohmann::json;

    /**
     * @class LobbyTest
     * @brief Fixture sending messages to a lobby and reading its answers.
     */
    class LobbyTest : public ::testing::Test
    {
      protected:
        /**
         * @brief Send a message to the lobby, and keep its answers.
         *
         * @param [in] connection : the sender
         * @param [in] message    : the message
         */
        void send(ConnectionId connection, const json& message)
        {
            m_out = m_lobby.onMessage(connection, message.dump(), m_now);
        }

        /**
         * @brief Get the messages of a given type sent to a connection by the last call.
         */
        std::vector<json> received(ConnectionId connection, std::string_view type) const
        {
            std::vector<json> messages;

            for (const Outgoing& out : m_out)
            {
                json message = json::parse(out.payload);
                if (out.connection == connection && message["type"] == type)
                {
                    messages.push_back(message);
                }
            }

            return messages;
        }

        /**
         * @brief Get the last message of a given type sent to a connection by the last call (fails if none).
         */
        json last(ConnectionId connection, std::string_view type) const
        {
            std::vector<json> messages = this->received(connection, type);
            EXPECT_FALSE(messages.empty()) << "No \"" << type << "\" message for connection " << connection;
            return messages.empty() ? json::object() : messages.back();
        }

        /**
         * @brief Say hello and return the session token.
         */
        std::string hello(ConnectionId connection, const std::string& name)
        {
            this->send(connection, {
                                       {"type", "hello"},
                                       {"name", name   }
            });
            return this->last(connection, "welcome")["token"];
        }

        /**
         * @brief Create a room and return its code.
         */
        std::string createRoom(ConnectionId connection, const std::string& color = "white")
        {
            this->send(connection, {
                                       {"type",  "create_room"},
                                       {"color", color        }
            });
            return this->last(connection, "room_joined")["code"];
        }

        Lobby m_lobby;
        std::vector<Outgoing> m_out;
        Clock::time_point m_now = Clock::now();
    };

    // ---------------------------------------------------------------------
    // 1. PROTOCOL AND SESSIONS
    // ---------------------------------------------------------------------

    // Scenario: malformed messages and messages before hello are refused.
    TEST_F(LobbyTest, InvalidMessages)
    {
        m_out = m_lobby.onMessage(1, "not json", m_now);
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(1, json::array());
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(1, {
                          {"name", "alice"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(1, {
                          {"type", "create_room"}
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Send \"hello\" first");

        this->hello(1, "alice");
        this->send(1, {
                          {"type", "fly"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);
    }

    // Scenario: hello creates a session with a token and a validated name.
    TEST_F(LobbyTest, Hello)
    {
        this->send(1, {
                          {"type", "hello"    },
                          {"name", "  alice  "}
        });
        json welcome = this->last(1, "welcome");

        EXPECT_EQ(welcome["name"], "alice");
        EXPECT_EQ(welcome["token"].get<std::string>().size(), 32);

        this->send(2, {
                          {"type", "hello"}
        });
        EXPECT_EQ(this->last(2, "welcome")["name"], "Anonymous");

        this->send(3, {
                          {"type", "hello"},
                          {"name", "   "  }
        });
        EXPECT_EQ(this->received(3, "error").size(), 1);

        this->send(3, {
                          {"type", "hello"},
                          {"name", std::string(Lobby::MAX_NAME_SIZE + 1, 'a')}
        });
        EXPECT_EQ(this->received(3, "error").size(), 1);

        this->send(3, {
                          {"type", "hello"},
                          {"name", "a\nb" }
        });
        EXPECT_EQ(this->received(3, "error").size(), 1);
    }

    // Scenario: a session can be resumed from another connection, which takes it over.
    TEST_F(LobbyTest, SessionTakeover)
    {
        std::string token = this->hello(1, "alice");

        this->send(2, {
                          {"type",  "hello"},
                          {"token", token  }
        });
        EXPECT_EQ(this->last(2, "welcome")["token"], token);
        EXPECT_EQ(this->last(2, "welcome")["name"], "alice");
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(1, {
                          {"type", "create_room"}
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Send \"hello\" first");

        // An unknown token creates a new session
        this->send(3, {
                          {"type",  "hello"  },
                          {"token", "unknown"}
        });
        EXPECT_NE(this->last(3, "welcome")["token"], "unknown");
    }

    // ---------------------------------------------------------------------
    // 2. ROOMS
    // ---------------------------------------------------------------------

    // Scenario: create a room, a second player joins it and the game starts.
    TEST_F(LobbyTest, CreateAndJoinRoom)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");

        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "black"      }
        });
        json joined = this->last(1, "room_joined");
        std::string code = joined["code"];

        EXPECT_EQ(code.size(), Lobby::CODE_SIZE);
        EXPECT_EQ(joined["role"], "black");

        json state = this->last(1, "state")["room"];
        EXPECT_EQ(state["phase"], "waiting");
        EXPECT_EQ(state["players"]["black"]["name"], "alice");
        EXPECT_TRUE(state["players"]["white"].is_null());
        EXPECT_TRUE(state["legalMoves"].empty());

        // Codes are case insensitive
        std::string lowerCode = code;
        std::ranges::transform(lowerCode, lowerCode.begin(), [](unsigned char c) { return std::tolower(c); });

        this->send(2, {
                          {"type", "join_room"},
                          {"code", lowerCode  }
        });
        EXPECT_EQ(this->last(2, "room_joined")["role"], "white");

        // Both players get the new state
        for (ConnectionId connection : {1, 2})
        {
            state = this->last(connection, "state")["room"];
            EXPECT_EQ(state["phase"], "playing");
            EXPECT_EQ(state["sideToMove"], "white");
            EXPECT_EQ(state["legalMoves"].size(), 20);
            EXPECT_EQ(state["players"]["white"]["name"], "bob");
            EXPECT_TRUE(state["players"]["white"]["connected"]);
        }
    }

    // Scenario: unknown rooms, started games, unknown opponents and engine levels are refused.
    TEST_F(LobbyTest, InvalidJoinAndCreate)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");
        this->hello(3, "carol");

        this->send(1, {
                          {"type",     "create_room"},
                          {"opponent", "robot"      }
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Invalid opponent: robot");

        this->send(1, {
                          {"type",     "create_room"},
                          {"opponent", "ai"         },
                          {"level",    "grandmaster"}
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Invalid level: grandmaster");

        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "purple"     }
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(2, {
                          {"type", "join_room"},
                          {"code", "ZZZZZZ"   }
        });
        EXPECT_EQ(this->received(2, "error").size(), 1);

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        this->send(3, {
                          {"type", "join_room"},
                          {"code", code       }
        });
        EXPECT_EQ(this->received(3, "error").size(), 1);

        // A player in a running game can't create or join another room
        this->send(1, {
                          {"type", "create_room"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);
        EXPECT_EQ(m_lobby.getRoomsCount(), 1);
    }

    // Scenario: spectators join with the same code and receive every state.
    TEST_F(LobbyTest, Spectate)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");
        this->hello(3, "carol");

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        this->send(3, {
                          {"type", "join_room"},
                          {"code", code       },
                          {"as",   "spectator"}
        });
        EXPECT_EQ(this->last(3, "room_joined")["role"], "spectator");
        EXPECT_EQ(this->last(1, "state")["room"]["spectators"], 1);

        this->send(1, {
                          {"type", "move"},
                          {"uci",  "e2e4"}
        });
        for (ConnectionId connection : {1, 2, 3})
        {
            json state = this->last(connection, "state")["room"];
            EXPECT_EQ(state["moves"], json::array({"e2e4"}));
            EXPECT_EQ(state["fen"], "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
        }

        // Spectators can't play
        this->send(3, {
                          {"type", "move"},
                          {"uci",  "e7e5"}
        });
        EXPECT_EQ(this->received(3, "error").size(), 1);
        EXPECT_TRUE(this->received(1, "state").empty());
    }

    // Scenario: a full game through the protocol, ended by a checkmate.
    TEST_F(LobbyTest, PlayUntilCheckmate)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");

        std::string code = this->createRoom(1, "white");
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        // Not your turn
        this->send(2, {
                          {"type", "move"},
                          {"uci",  "e7e5"}
        });
        EXPECT_EQ(this->last(2, "error")["message"], "It is not your turn");

        this->send(1, {
                          {"type", "move"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);

        for (auto [connection, uci] : {
                 std::pair{1, "f2f3"},
                 {2, "e7e5"},
                 {1, "g2g4"},
                 {2, "d8h4"}
        })
        {
            this->send(connection, {
                                       {"type", "move"},
                                       {"uci",  uci   }
            });
            ASSERT_TRUE(this->received(connection, "error").empty()) << uci;
        }

        json state = this->last(1, "state")["room"];
        EXPECT_EQ(state["phase"], "finished");
        EXPECT_EQ(state["result"]["winner"], "black");
        EXPECT_EQ(state["result"]["reason"], "checkmate");
        EXPECT_TRUE(state["check"]);
        EXPECT_TRUE(state["legalMoves"].empty());
    }

    // Scenario: draw offer, then acceptation, through the protocol.
    TEST_F(LobbyTest, DrawByAgreement)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        this->send(1, {
                          {"type", "offer_draw"}
        });
        EXPECT_EQ(this->last(2, "state")["room"]["drawOffer"], "white");

        this->send(2, {
                          {"type", "accept_draw"}
        });
        json state = this->last(1, "state")["room"];
        EXPECT_EQ(state["phase"], "finished");
        EXPECT_TRUE(state["result"]["winner"].is_null());
        EXPECT_EQ(state["result"]["reason"], "agreement");
    }

    // Scenario: leaving a waiting room removes it, leaving a running game requires to resign.
    TEST_F(LobbyTest, LeaveRoom)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");

        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->createRoom(1);
        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->received(1, "room_left").size(), 1);
        EXPECT_EQ(m_lobby.getRoomsCount(), 0);

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Your game is not over: resign first");

        this->send(1, {
                          {"type", "resign"}
        });
        EXPECT_EQ(this->last(2, "state")["room"]["result"]["winner"], "black");

        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->received(1, "room_left").size(), 1);
        EXPECT_FALSE(this->last(2, "state")["room"]["players"]["white"]["connected"]);

        // After a finished game, a new room can be created directly
        this->createRoom(2);
        EXPECT_EQ(m_lobby.getRoomsCount(), 2);
    }

    // ---------------------------------------------------------------------
    // 3. DISCONNECTIONS
    // ---------------------------------------------------------------------

    // Scenario: a disconnected player keeps its seat and gets back in its room with its token.
    TEST_F(LobbyTest, Reconnection)
    {
        std::string token = this->hello(1, "alice");
        this->hello(2, "bob");

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });
        this->send(1, {
                          {"type", "move"},
                          {"uci",  "e2e4"}
        });

        m_out = m_lobby.onDisconnect(1, m_now);
        EXPECT_FALSE(this->last(2, "state")["room"]["players"]["white"]["connected"]);

        this->send(3, {
                          {"type",  "hello"},
                          {"token", token  }
        });
        EXPECT_EQ(this->last(3, "room_joined")["code"], code);
        EXPECT_EQ(this->last(3, "room_joined")["role"], "white");
        EXPECT_EQ(this->last(3, "state")["room"]["moves"], json::array({"e2e4"}));
        EXPECT_TRUE(this->last(2, "state")["room"]["players"]["white"]["connected"]);
    }

    // Scenario: rooms without connected participants are purged after the inactivity timeout.
    TEST_F(LobbyTest, Purge)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");

        std::string code = this->createRoom(1);
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        m_lobby.onDisconnect(1, m_now);
        EXPECT_EQ(m_lobby.purge(m_now + Lobby::INACTIVITY_TIMEOUT * 2), 0); // bob is still connected

        m_lobby.onDisconnect(2, m_now);
        EXPECT_EQ(m_lobby.purge(m_now + Lobby::INACTIVITY_TIMEOUT / 2), 0);
        EXPECT_EQ(m_lobby.getPlayersCount(), 2);

        EXPECT_EQ(m_lobby.purge(m_now + Lobby::INACTIVITY_TIMEOUT), 1);
        EXPECT_EQ(m_lobby.getRoomsCount(), 0);
        EXPECT_EQ(m_lobby.getPlayersCount(), 0);
    }

    // ---------------------------------------------------------------------
    // 4. GAMES AGAINST THE ENGINE
    // ---------------------------------------------------------------------

    // Scenario: a game against the engine starts at once, the engine's seat is described in the state.
    TEST_F(LobbyTest, EngineGameStartsAtOnce)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "white"      },
                          {"opponent", "ai"         },
                          {"level",    "hard"       }
        });

        EXPECT_EQ(this->last(1, "room_joined")["role"], "white");
        json state = this->last(1, "state")["room"];
        EXPECT_EQ(state["phase"], "playing");
        EXPECT_EQ(state["players"]["white"]["name"], "alice");
        EXPECT_FALSE(state["players"]["white"]["ai"]);
        EXPECT_EQ(state["players"]["black"]["name"], "Engine (Hard)");
        EXPECT_TRUE(state["players"]["black"]["ai"]);
        EXPECT_EQ(state["players"]["black"]["level"], "hard");
        EXPECT_TRUE(state["players"]["black"]["connected"]);

        // White to move : nothing for the engine yet
        EXPECT_TRUE(m_lobby.takeEngineRequests().empty());
    }

    // Scenario: the engine plays white : its move is requested at once, and the medium level is the default.
    TEST_F(LobbyTest, EngineMovesFirstWithWhite)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "black"      },
                          {"opponent", "ai"         }
        });
        std::string code = this->last(1, "room_joined")["code"];
        EXPECT_EQ(this->last(1, "state")["room"]["players"]["white"]["level"], "medium");

        std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();
        ASSERT_EQ(requests.size(), 1);
        EXPECT_EQ(requests[0].code, code);
        EXPECT_EQ(requests[0].level, EngineLevel::MEDIUM);
        EXPECT_EQ(requests[0].game.m_state.m_sideToMove, engine::core::Color::WHITE);

        // Taken once
        EXPECT_TRUE(m_lobby.takeEngineRequests().empty());

        m_out = m_lobby.onEngineMove(code, requests[0].id, "e2e4", m_now);
        json state = this->last(1, "state")["room"];
        EXPECT_EQ(state["moves"], json::array({"e2e4"}));
        EXPECT_EQ(state["sideToMove"], "black");
        EXPECT_TRUE(m_lobby.takeEngineRequests().empty());
    }

    // Scenario: after each move of the player, the engine's move is requested, then played.
    TEST_F(LobbyTest, EngineAnswersEachMove)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "white"      },
                          {"opponent", "ai"         },
                          {"level",    "easy"       }
        });
        std::string code = this->last(1, "room_joined")["code"];

        for (auto [ours, theirs] : {
                 std::pair{"e2e4", "e7e5"},
                 std::pair{"g1f3", "b8c6"}
        })
        {
            this->send(1, {
                              {"type", "move"},
                              {"uci",  ours  }
            });

            // The engine's turn : the player can't move
            this->send(1, {
                              {"type", "move"},
                              {"uci",  "d2d4"}
            });
            EXPECT_EQ(this->last(1, "error")["message"], "It is not your turn");

            std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();
            ASSERT_EQ(requests.size(), 1);
            EXPECT_EQ(requests[0].game.getHistory().back().toUci(), ours);

            m_out = m_lobby.onEngineMove(code, requests[0].id, theirs, m_now);
            EXPECT_EQ(this->last(1, "state")["room"]["moves"].back(), theirs);
        }
    }

    // Scenario: answers to outdated requests are ignored (the player resigned meanwhile, the room was removed).
    TEST_F(LobbyTest, OutdatedEngineMovesAreIgnored)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "black"      },
                          {"opponent", "ai"         }
        });
        std::string code = this->last(1, "room_joined")["code"];
        std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();
        ASSERT_EQ(requests.size(), 1);

        // Wrong id, unknown room
        EXPECT_TRUE(m_lobby.onEngineMove(code, requests[0].id + 1, "e2e4", m_now).empty());
        EXPECT_TRUE(m_lobby.onEngineMove("ZZZZZZ", requests[0].id, "e2e4", m_now).empty());

        // The player resigns while the engine thinks
        this->send(1, {
                          {"type", "resign"}
        });
        EXPECT_EQ(this->last(1, "state")["room"]["result"]["winner"], "white");
        EXPECT_TRUE(m_lobby.onEngineMove(code, requests[0].id, "e2e4", m_now).empty());
    }

    // Scenario: the engine refuses draw offers, but the player can claim a draw.
    TEST_F(LobbyTest, EngineRefusesDrawOffers)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "white"      },
                          {"opponent", "ai"         }
        });
        this->send(1, {
                          {"type", "offer_draw"}
        });
        EXPECT_EQ(this->last(1, "error")["message"], "The engine doesn't accept draw offers");
    }

    // Scenario: a finished game against the engine can be left, and another one created.
    TEST_F(LobbyTest, LeaveAFinishedEngineGame)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "white"      },
                          {"opponent", "ai"         }
        });

        // A running game can't be left
        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->received(1, "error").size(), 1);

        this->send(1, {
                          {"type", "resign"}
        });
        this->send(1, {
                          {"type", "leave_room"}
        });
        EXPECT_EQ(this->received(1, "room_left").size(), 1);

        this->send(1, {
                          {"type",     "create_room"},
                          {"opponent", "ai"         }
        });
        EXPECT_EQ(this->received(1, "room_joined").size(), 1);
    }

    // Scenario: the number of running games against the engine is limited.
    TEST_F(LobbyTest, EngineGamesAreLimited)
    {
        for (ConnectionId connection = 1; connection <= Lobby::MAX_ENGINE_GAMES + 1; connection++)
        {
            this->hello(connection, std::format("player{}", connection));
            this->send(connection, {
                                       {"type",     "create_room"},
                                       {"color",    "white"      },
                                       {"opponent", "ai"         }
            });
        }

        const ConnectionId last = Lobby::MAX_ENGINE_GAMES + 1;
        EXPECT_EQ(this->last(last, "error")["message"],
                  "The engine is busy: too many games against it, try again later");

        // Once a game is over, a new one can start
        this->send(1, {
                          {"type", "resign"}
        });
        this->send(last, {
                             {"type",     "create_room"},
                             {"opponent", "ai"         }
        });
        EXPECT_EQ(this->received(last, "room_joined").size(), 1);
    }

    // Scenario: an abandoned game against the engine is purged like any other room.
    TEST_F(LobbyTest, AbandonedEngineGameIsPurged)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "black"      },
                          {"opponent", "ai"         }
        });
        std::string code = this->last(1, "room_joined")["code"];
        std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();

        m_lobby.onDisconnect(1, m_now);
        EXPECT_EQ(m_lobby.purge(m_now + Lobby::INACTIVITY_TIMEOUT), 1);
        EXPECT_EQ(m_lobby.getRoomsCount(), 0);

        // The engine's answer arrives after the purge
        EXPECT_TRUE(m_lobby.onEngineMove(code, requests[0].id, "e2e4", m_now).empty());
    }

    // ---------------------------------------------------------------------
    // CLOCK
    // ---------------------------------------------------------------------

    using namespace std::chrono_literals;

    // Scenario: a room is created with a time control, sent in its state ; an unknown one is refused.
    TEST_F(LobbyTest, TimeControlAtCreation)
    {
        this->hello(1, "alice");
        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "white"      },
                          {"time",  "5+3"        }
        });
        json clock = this->last(1, "state")["room"]["clock"];
        EXPECT_EQ(clock["white"], 300'000);
        EXPECT_EQ(clock["black"], 300'000);
        EXPECT_EQ(clock["increment"], 3'000);
        EXPECT_EQ(clock["control"], "5+3");

        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "white"      },
                          {"time",  "1+0"        }
        });
        EXPECT_EQ(this->last(1, "error")["message"], "Invalid time control: 1+0");

        this->createRoom(1);
        EXPECT_TRUE(this->last(1, "state")["room"]["clock"].is_null());
    }

    // Scenario: the lobby ends a game whose player to move ran out of time, and tells both players.
    TEST_F(LobbyTest, FlagFallsBetweenMessages)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");
        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "white"      },
                          {"time",  "3+2"        }
        });
        std::string code = this->last(1, "room_joined")["code"];
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        EXPECT_TRUE(m_lobby.checkClocks(m_now + 179s).empty());
        m_out = m_lobby.checkClocks(m_now + 180s);
        for (ConnectionId connection : {1, 2})
        {
            json state = this->last(connection, "state")["room"];
            EXPECT_EQ(state["result"]["reason"], "timeout");
            EXPECT_EQ(state["result"]["winner"], "black");
            EXPECT_EQ(state["clock"]["white"], 0);
        }
        EXPECT_TRUE(m_lobby.checkClocks(m_now + 181s).empty());
    }

    // Scenario: a move sent after the time ran out ends the game instead.
    TEST_F(LobbyTest, LateMoveEndsTheGame)
    {
        this->hello(1, "alice");
        this->hello(2, "bob");
        this->send(1, {
                          {"type",  "create_room"},
                          {"color", "white"      },
                          {"time",  "3+2"        }
        });
        std::string code = this->last(1, "room_joined")["code"];
        this->send(2, {
                          {"type", "join_room"},
                          {"code", code       }
        });

        m_now += 181s;
        this->send(1, {
                          {"type", "move"},
                          {"uci",  "e2e4"}
        });
        EXPECT_EQ(this->last(2, "state")["room"]["result"]["reason"], "timeout");
        EXPECT_TRUE(this->last(1, "state")["room"]["moves"].empty());
    }

    // Scenario: on a clock, the engine gets a share of its time left ; Max a larger one, none without a clock.
    TEST_F(LobbyTest, EngineTimeBudget)
    {
        this->hello(1, "alice");
        for (const auto& [level, budget] : {
                 std::pair{"hard", 600'000 / 30 + 2'500},
                 std::pair{"max",  600'000 / 20 + 2'500}
        })
        {
            this->send(1, {
                              {"type",     "create_room"},
                              {"color",    "black"      },
                              {"opponent", "ai"         },
                              {"level",    level        },
                              {"time",     "10+5"       }
            });
            std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();
            ASSERT_EQ(requests.size(), 1);
            EXPECT_EQ(requests[0].budget, std::chrono::milliseconds{budget});
            this->send(1, {
                              {"type", "resign"}
            });
        }

        this->send(1, {
                          {"type",     "create_room"},
                          {"color",    "black"      },
                          {"opponent", "ai"         }
        });
        std::vector<EngineRequest> requests = m_lobby.takeEngineRequests();
        ASSERT_EQ(requests.size(), 1);
        EXPECT_EQ(requests[0].budget.count(), 0);
    }

} // namespace test
