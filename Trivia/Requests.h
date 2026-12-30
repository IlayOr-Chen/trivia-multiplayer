#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

class IRequestHandler;

/**
 * @brief Binary protocol request opcodes sent by clients to the server.
 */
enum class RequestId : uint8_t
{
    KEY_EXCHANGE_INIT = 5,
    SESSION_KEY = 7,
    LOGOUT = 10,
    GET_ROOMS = 20,
    GET_PLAYERS_IN_ROOM = 30,
    GET_HIGH_SCORE = 40,
    GET_PERSONAL_STATS = 50,
    JOIN_ROOM = 60,
    CREATE_ROOM = 70,
    CLOSE_ROOM = 80,
    START_GAME = 90,
    GET_ROOM_STATE = 100,
    LEAVE_ROOM = 110,
    LEAVE_GAME = 120,
    GET_QUESTION = 130,
    SUBMIT_ANSWER = 140,
    SIGNUP = 150,
    GET_GAME_RESULTS = 160,
    ADD_QUESTION = 170,
    JOIN_HEAD_TO_HEAD = 180,
    LOGIN = 200
};

/**
 * @brief Payload for a LOGIN request.
 */
struct LoginRequest
{
    std::string username;
    std::string password;
};

/**
 * @brief Payload for a SIGNUP request (includes v1.0.4 extended profile fields).
 */
struct SignUpRequest
{
    std::string username;
    std::string password;
    std::string email;
    std::string address;
    std::string phone;
    std::string birthDate;
};

/**
 * @brief Payload for a GET_PLAYERS_IN_ROOM request.
 */
struct GetPlayersInRoomRequest
{
    unsigned int roomId = 0;
};

/**
 * @brief Payload for a JOIN_ROOM request.
 */
struct JoinRoomRequest
{
    unsigned int roomId = 0;
};

/**
 * @brief Payload for a CREATE_ROOM request.
 */
struct CreateRoomRequest
{
    std::string roomName;
    unsigned int maxUsers = 0;
    unsigned int questionCount = 0;
    unsigned int answerTimeout = 0;
};

/**
 * @brief Payload for a SUBMIT_ANSWER request during gameplay (v4.0.0).
 */
struct SubmitAnswerRequest
{
    unsigned int answerId = 0;
};

/**
 * @brief Payload for an ADD_QUESTION request adding a custom trivia question (v4.0.1 bonus).
 */
struct AddQuestionRequest
{
    std::string question;
    std::string correctAnswer;
    std::string wrongAnswer1;
    std::string wrongAnswer2;
    std::string wrongAnswer3;
};

/**
 * @brief Result returned by a request handler after processing a client packet.
 */
struct RequestResult
{
    std::vector<unsigned char> response;
    IRequestHandler* newHandler = nullptr;
};

/**
 * @brief Parsed incoming request envelope handed to the active state handler.
 */
struct RequestInfo
{
    RequestId id = RequestId::LOGIN;
    std::time_t receivalTime = 0;
    std::vector<unsigned char> buffer;
};
