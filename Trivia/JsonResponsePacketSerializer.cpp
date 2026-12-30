#include "JsonResponsePacketSerializer.h"

/**
 * @brief Encodes a binary protocol frame: [1B opcode][4B big-endian length][payload bytes].
 * @param code Protocol response opcode.
 * @param payload Serialized UTF-8 JSON string or raw encrypted ciphertext bytes.
 * @return Framed byte vector ready to write directly to a TCP socket.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::buildPacket(uint8_t code, const std::string& payload)
{
    const uint32_t length = static_cast<uint32_t>(payload.size());
    std::vector<unsigned char> buffer;
    buffer.reserve(Protocol::HEADER_SIZE_BYTES + payload.size());

    // Byte 0: 1-byte message opcode
    buffer.push_back(static_cast<unsigned char>(code));

    // Bytes 1..4: 32-bit unsigned payload length in big-endian (network byte order)
    buffer.push_back(static_cast<unsigned char>((length >> 24) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>((length >> 16) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>((length >> 8) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>(length & Protocol::BYTE_MASK));

    // Bytes 5..N: raw payload bytes
    buffer.insert(buffer.end(), payload.begin(), payload.end());
    return buffer;
}

/**
 * @brief Serializes a LoginResponse into a binary frame with opcode LOGIN_RESPONSE.
 * @param res LoginResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeLoginResponse(const LoginResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LOGIN_RESPONSE, j.dump());
}

/**
 * @brief Serializes a SignupResponse into a binary frame with opcode SIGNUP_RESPONSE.
 * @param res SignupResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeSignupResponse(const SignupResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(SIGNUP_RESPONSE, j.dump());
}

/**
 * @brief Serializes an ErrorResponse into a binary frame with opcode ERROR_RESPONSE.
 * @param res ErrorResponse containing the human-readable error message.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeErrorResponse(const ErrorResponse& res)
{
    json j = { { "message", res.message } };
    return buildPacket(ERROR_RESPONSE, j.dump());
}

/**
 * @brief Serializes a LogoutResponse into a binary frame with opcode LOGOUT_RESPONSE.
 * @param res LogoutResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeLogoutResponse(const LogoutResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LOGOUT_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetRoomsResponse listing all joinable rooms as a JSON array.
 * @param res GetRoomsResponse containing status and RoomData list.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetRoomsResponse(const GetRoomsResponse& res)
{
    json roomsJson = json::array();
    for (const RoomData& room : res.rooms)
    {
        roomsJson.push_back({
            { "id", room.id },
            { "name", room.name },
            { "maxPlayers", room.maxPlayers },
            { "numOfQuestionsInGame", room.numOfQuestionsInGame },
            { "timePerQuestion", room.timePerQuestion },
            { "isActive", room.isActive ? 1 : 0 }
        });
    }

    json j = {
        { "status", res.status },
        { "rooms", roomsJson }
    };
    return buildPacket(GET_ROOMS_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetPlayersInRoomResponse containing member usernames.
 * @param res GetPlayersInRoomResponse containing status and players vector.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(const GetPlayersInRoomResponse& res)
{
    json j = {
        { "status", res.status },
        { "players", res.players }
    };
    return buildPacket(GET_PLAYERS_IN_ROOM_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetHighScoreResponse containing top-ranked [username, score] pairs.
 * @param res GetHighScoreResponse containing status and statistics vector.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetHighScoreResponse(const GetHighScoreResponse& res)
{
    json j = {
        { "status", res.status },
        { "statistics", res.statistics }
    };
    return buildPacket(GET_HIGH_SCORE_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetPersonalStatsResponse containing a player's career metrics.
 * @param res GetPersonalStatsResponse containing status and formatted statistics vector.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(const GetPersonalStatsResponse& res)
{
    json j = {
        { "status", res.status },
        { "statistics", res.statistics }
    };
    return buildPacket(GET_PERSONAL_STATS_RESPONSE, j.dump());
}

/**
 * @brief Serializes a JoinRoomResponse with opcode JOIN_ROOM_RESPONSE.
 * @param res JoinRoomResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeJoinRoomResponse(const JoinRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(JOIN_ROOM_RESPONSE, j.dump());
}

/**
 * @brief Serializes a CreateRoomResponse with opcode CREATE_ROOM_RESPONSE.
 * @param res CreateRoomResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeCreateRoomResponse(const CreateRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(CREATE_ROOM_RESPONSE, j.dump());
}

/**
 * @brief Serializes a CloseRoomResponse with opcode CLOSE_ROOM_RESPONSE.
 * @param res CloseRoomResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeCloseRoomResponse(const CloseRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(CLOSE_ROOM_RESPONSE, j.dump());
}

/**
 * @brief Serializes a StartGameResponse with opcode START_GAME_RESPONSE.
 * @param res StartGameResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeStartGameResponse(const StartGameResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(START_GAME_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetRoomStateResponse describing live lobby configuration and players.
 * @param res GetRoomStateResponse snapshot.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetRoomStateResponse(const GetRoomStateResponse& res)
{
    json j = {
        { "status", res.status },
        { "roomName", res.roomName },
        { "hasGameBegun", res.hasGameBegun },
        { "players", res.players },
        { "maxPlayers", res.maxPlayers },
        { "questionCount", res.questionCount },
        { "answerTimeout", res.answerTimeout }
    };
    return buildPacket(GET_ROOM_STATE_RESPONSE, j.dump());
}

/**
 * @brief Serializes a LeaveRoomResponse with opcode LEAVE_ROOM_RESPONSE.
 * @param res LeaveRoomResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeLeaveRoomResponse(const LeaveRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LEAVE_ROOM_RESPONSE, j.dump());
}

/**
 * @brief Serializes a LeaveGameResponse with opcode LEAVE_GAME_RESPONSE (v4.0.0).
 * @param res LeaveGameResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeLeaveGameResponse(const LeaveGameResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LEAVE_GAME_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetQuestionResponse with shuffled answers mapped by stringified IDs "1".."4".
 * @param res GetQuestionResponse containing status, question prompt, and answer map.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetQuestionResponse(const GetQuestionResponse& res)
{
    json answersJson = json::object();
    for (const auto& entry : res.answers)
    {
        answersJson[std::to_string(entry.first)] = entry.second;
    }

    json j = {
        { "status", res.status },
        { "question", res.question },
        { "answers", answersJson }
    };
    return buildPacket(GET_QUESTION_RESPONSE, j.dump());
}

/**
 * @brief Serializes a SubmitAnswerResponse confirming receipt and revealing correctAnswerId (v4.0.0).
 * @param res SubmitAnswerResponse containing status and correctAnswerId.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeSubmitAnswerResponse(const SubmitAnswerResponse& res)
{
    json j = {
        { "status", res.status },
        { "correctAnswerId", res.correctAnswerId }
    };
    return buildPacket(SUBMIT_ANSWER_RESPONSE, j.dump());
}

/**
 * @brief Serializes a GetGameResultsResponse carrying the ranked player results array (v4.0.0).
 * @param res GetGameResultsResponse containing status and sorted PlayerResults rows.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetGameResultsResponse(const GetGameResultsResponse& res)
{
    json resultsJson = json::array();
    for (const PlayerResults& row : res.results)
    {
        resultsJson.push_back({
            { "username", row.username },
            { "correctAnswerCount", row.correctAnswerCount },
            { "wrongAnswerCount", row.wrongAnswerCount },
            { "averageAnswerTime", row.averageAnswerTime },
            { "score", row.score }
        });
    }

    json j = {
        { "status", res.status },
        { "results", resultsJson }
    };
    return buildPacket(GET_GAME_RESULTS_RESPONSE, j.dump());
}

/**
 * @brief Serializes an AddQuestionResponse with opcode ADD_QUESTION_RESPONSE (v4.0.1 bonus).
 * @param res AddQuestionResponse containing operation status.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeAddQuestionResponse(const AddQuestionResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(ADD_QUESTION_RESPONSE, j.dump());
}

/**
 * @brief Serializes a JoinHeadToHeadResponse indicating roomId, admin role, and match status (v4.0.1).
 * @param res JoinHeadToHeadResponse containing matchmaking metadata.
 * @return Framed binary response packet.
 */
std::vector<unsigned char> JsonResponsePacketSerializer::serializeJoinHeadToHeadResponse(const JoinHeadToHeadResponse& res)
{
    json j = {
        { "status", res.status },
        { "roomId", res.roomId },
        { "isAdmin", res.isAdmin },
        { "isMatched", res.isMatched }
    };
    return buildPacket(JOIN_HEAD_TO_HEAD_RESPONSE, j.dump());
}
