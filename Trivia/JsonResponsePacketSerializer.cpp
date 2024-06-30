#include "JsonResponsePacketSerializer.h"

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLoginResponse(const LoginResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LOGIN_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeSignupResponse(const SignupResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, SIGNUP_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeErrorResponse(const ErrorResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["message"] = res.message;

    pushToBuff(buffer, ERROR_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLogoutResponse(const LogoutResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LOGOUT_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetRoomsResponse(const GetRoomsResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    std::string jsonStr = "{";
    jsonStr += "\"status\":" + std::to_string(res.status) + ",";
    jsonStr += "\"rooms\":[";

    for (i = 0; i < res.rooms.size(); ++i)
    {
        jsonStr += "{";
        jsonStr += "\"id\":" + std::to_string(res.rooms[i].id) + ",";
        jsonStr += "\"name\":\"" + res.rooms[i].name + "\",";
        jsonStr += "\"maxPlayers\":" + std::to_string(res.rooms[i].maxPlayers) + ",";
        jsonStr += "\"numOfQuestionsInGame\":" + std::to_string(res.rooms[i].numOfQuestionsInGame) + ",";
        jsonStr += "\"timePerQuestion\":" + std::to_string(res.rooms[i].timePerQuestion) + ",";
        jsonStr += "\"isActive\":" + std::to_string(res.rooms[i].isActive ? 1 : 0);
        jsonStr += "}";

        if (i < res.rooms.size() - 1)
        {
            jsonStr += ",";
        }
    }

    jsonStr += "]}";
    pushToBuff(buffer, GET_ROOMS_RESPONSE, jsonStr);


    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(const GetPlayersInRoomResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    for (i = 0; i < res.players.size(); i++)
    {
        j["players"].push_back(res.players[i]);
    }

    pushToBuff(buffer, GET_PLAYERS_IN_ROOM_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetHighScoreResponse(const GetHighScoreResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    for (i = 0; i < res.statistics.size(); i++)
    {
        j["statistics"].push_back(res.statistics[i]);
    }

    pushToBuff(buffer, GET_HIGH_SCORE_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(const GetPersonalStatsResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    for (i = 0; i < res.statistics.size(); i++)
    {
        j["statistics"].push_back(res.statistics[i]);
    }

    pushToBuff(buffer, GET_PERSONAL_STATS_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeJoinRoomResponse(const JoinRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, JOIN_ROOM_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeCreateRoomResponse(const CreateRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, CREATE_ROOM_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeCloseRoomResponse(const CloseRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, CLOSE_ROOM_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeStartGameResponse(const StartGameResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, START_GAME_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetRoomStateResponse(const GetRoomStateResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;
    j["roomName"] = res.roomName;
    j["hasGameBegun"] = res.hasGameBegun;

    for (i = 0; i < res.players.size(); i++)
    {
        j["players"].push_back(res.players[i]);
    }

    j["maxPlayers"] = res.maxPlayers;
    j["questionCount"] = res.questionCount;
    j["answerTimeout"] = res.answerTimeout;

    pushToBuff(buffer, GET_ROOM_STATE_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLeaveRoomResponse(const LeaveRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LEAVE_ROOM_RESPONSE, j.dump());

    return buffer;
}

template <typename T>
void JsonResponsePacketSerializer::convertToBinary(std::vector<unsigned char>& buff, const T numToConvert, const int numOfBits)
{
    unsigned char bit;

    for (int i = numOfBits - 1; i >= 0; --i)
    {
        // shift the bits to the right and extract the least significant bit:
        bit = (numToConvert >> i) & 1;

        if (bit == 1)
        {
            buff.push_back('1');
        }
        else
        {
            buff.push_back('0');
        }
    }
}

void JsonResponsePacketSerializer::pushToBuff(std::vector<unsigned char>& buff, const int code, const std::string jsonStr)
{
    int i = 0;

    // push the code
    convertToBinary(buff, code, NUM_OF_BITS);

    // push the legnth 
    convertToBinary(buff, jsonStr.length(), DATA_LENGTH_BYTES * NUM_OF_BITS);

    // push the data
    for (i = 0; i < jsonStr.length(); i++)
    {
        convertToBinary(buff, jsonStr[i], NUM_OF_BITS);
    }
}
