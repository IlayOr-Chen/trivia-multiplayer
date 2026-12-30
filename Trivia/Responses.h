#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "Game.h"
#include "RoomManager.h"

/**
 * @brief Binary protocol response opcodes sent by the server to clients.
 */
enum ResponseCodes : uint8_t
{
    KEY_EXCHANGE_RESPONSE = 6,
    SESSION_KEY_ACK = 8,
    LOGOUT_RESPONSE = 11,
    GET_ROOMS_RESPONSE = 21,
    GET_PLAYERS_IN_ROOM_RESPONSE = 31,
    GET_HIGH_SCORE_RESPONSE = 41,
    GET_PERSONAL_STATS_RESPONSE = 51,
    JOIN_ROOM_RESPONSE = 61,
    CREATE_ROOM_RESPONSE = 71,
    CLOSE_ROOM_RESPONSE = 81,
    START_GAME_RESPONSE = 91,
    GET_ROOM_STATE_RESPONSE = 101,
    LEAVE_ROOM_RESPONSE = 111,
    LEAVE_GAME_RESPONSE = 121,
    GET_QUESTION_RESPONSE = 131,
    SUBMIT_ANSWER_RESPONSE = 141,
    SIGNUP_RESPONSE = 151,
    GET_GAME_RESULTS_RESPONSE = 161,
    ADD_QUESTION_RESPONSE = 171,
    JOIN_HEAD_TO_HEAD_RESPONSE = 181,
    LOGIN_RESPONSE = 201,
    ERROR_RESPONSE = 250
};

/**
 * @brief Response payload for a login operation.
 */
struct LoginResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for a signup operation.
 */
struct SignupResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload describing an error condition.
 */
struct ErrorResponse
{
    std::string message;
};

/**
 * @brief Response payload for a logout operation.
 */
struct LogoutResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload listing all currently joinable/active rooms.
 */
struct GetRoomsResponse
{
    unsigned int status = 0;
    std::vector<RoomData> rooms;
};

/**
 * @brief Response payload listing all usernames in a specific room.
 */
struct GetPlayersInRoomResponse
{
    unsigned int status = 0;
    std::vector<std::string> players;
};

/**
 * @brief Response payload containing leaderboard high scores.
 */
struct GetHighScoreResponse
{
    unsigned int status = 0;
    std::vector<std::string> statistics;
};

/**
 * @brief Response payload containing personal statistics for the logged-in user.
 */
struct GetPersonalStatsResponse
{
    unsigned int status = 0;
    std::vector<std::string> statistics;
};

/**
 * @brief Response payload for joining a room.
 */
struct JoinRoomResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for creating a room.
 */
struct CreateRoomResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for closing a room.
 */
struct CloseRoomResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for starting a game.
 */
struct StartGameResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload describing the current lobby state of a room.
 */
struct GetRoomStateResponse
{
    unsigned int status = 0;
    std::string roomName;
    bool hasGameBegun = false;
    std::vector<std::string> players;
    unsigned int maxPlayers = 0;
    unsigned int questionCount = 0;
    unsigned int answerTimeout = 0;
};

/**
 * @brief Response payload for leaving a room.
 */
struct LeaveRoomResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for leaving an active game (v4.0.0).
 */
struct LeaveGameResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload carrying the next trivia question and shuffled answers (v4.0.0).
 */
struct GetQuestionResponse
{
    unsigned int status = 0;
    std::string question;
    std::map<unsigned int, std::string> answers;
};

/**
 * @brief Response payload confirming an answer submission and revealing the correct answer ID (v4.0.0).
 */
struct SubmitAnswerResponse
{
    unsigned int status = 0;
    unsigned int correctAnswerId = 0;
};

/**
 * @brief Response payload carrying ranked final game results once all players finish (v4.0.0).
 */
struct GetGameResultsResponse
{
    unsigned int status = 0;
    std::vector<PlayerResults> results;
};

/**
 * @brief Response payload for adding a new custom question to the database (v4.0.1 bonus).
 */
struct AddQuestionResponse
{
    unsigned int status = 0;
};

/**
 * @brief Response payload for entering Head-to-Head 1v1 matchmaking (v4.0.1 bonus).
 */
struct JoinHeadToHeadResponse
{
    unsigned int status = 0;
    unsigned int roomId = 0;
    bool isAdmin = false;
    bool isMatched = false;
};
