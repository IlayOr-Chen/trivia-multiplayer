#include "JsonResponsePacketSerializer.h"

std::vector<unsigned char> JsonResponsePacketSerializer::buildPacket(uint8_t code, const std::string& payload)
{
    const uint32_t length = static_cast<uint32_t>(payload.size());
    std::vector<unsigned char> buffer;
    buffer.reserve(Protocol::HEADER_SIZE_BYTES + payload.size());

    // 1-byte message opcode
    buffer.push_back(static_cast<unsigned char>(code));

    // 4-byte payload length in network byte order (big-endian)
    buffer.push_back(static_cast<unsigned char>((length >> 24) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>((length >> 16) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>((length >> 8) & Protocol::BYTE_MASK));
    buffer.push_back(static_cast<unsigned char>(length & Protocol::BYTE_MASK));

    // Raw payload bytes
    buffer.insert(buffer.end(), payload.begin(), payload.end());
    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLoginResponse(const LoginResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LOGIN_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeSignupResponse(const SignupResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(SIGNUP_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeErrorResponse(const ErrorResponse& res)
{
    json j = { { "message", res.message } };
    return buildPacket(ERROR_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLogoutResponse(const LogoutResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LOGOUT_RESPONSE, j.dump());
}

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

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(const GetPlayersInRoomResponse& res)
{
    json j = {
        { "status", res.status },
        { "players", res.players }
    };
    return buildPacket(GET_PLAYERS_IN_ROOM_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetHighScoreResponse(const GetHighScoreResponse& res)
{
    json j = {
        { "status", res.status },
        { "statistics", res.statistics }
    };
    return buildPacket(GET_HIGH_SCORE_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(const GetPersonalStatsResponse& res)
{
    json j = {
        { "status", res.status },
        { "statistics", res.statistics }
    };
    return buildPacket(GET_PERSONAL_STATS_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeJoinRoomResponse(const JoinRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(JOIN_ROOM_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeCreateRoomResponse(const CreateRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(CREATE_ROOM_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeCloseRoomResponse(const CloseRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(CLOSE_ROOM_RESPONSE, j.dump());
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeStartGameResponse(const StartGameResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(START_GAME_RESPONSE, j.dump());
}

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

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLeaveRoomResponse(const LeaveRoomResponse& res)
{
    json j = { { "status", res.status } };
    return buildPacket(LEAVE_ROOM_RESPONSE, j.dump());
}
