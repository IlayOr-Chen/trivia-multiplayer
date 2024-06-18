#include "JsonResponsePacketSerializer.h"

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLoginResponse(LoginResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LOGIN_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeSignupResponse(SignupResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, SIGNUP_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeErrorResponse(ErrorResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["message"] = res.message;

    pushToBuff(buffer, ERROR_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLogoutResponse(LogoutResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LOGOUT_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetRoomsResponse(GetRoomsResponse res)
{
    int i = 0;
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    for (i = 0; i < res.rooms.size(); i++)
    {
        json current;
        current["name"] = res.rooms[i].name;
        current["maxPlayers"] = res.rooms[i].maxPlayers;
        current["numOfQuestionsInGame"] = res.rooms[i].numOfQuestionsInGame;
        current["timePerQuestion"] = res.rooms[i].timePerQuestion;
        current["id"] = res.rooms[i].id;
        current["isActive"] = res.rooms[i].isActive;

        j["rooms"].push_back(current);
    }

    pushToBuff(buffer, GET_ROOMS_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(GetPlayersInRoomResponse res)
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

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetHighScoreResponse(GetHighScoreResponse res)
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

std::vector<unsigned char> JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(GetPersonalStatsResponse res)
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

std::vector<unsigned char> JsonResponsePacketSerializer::serializeJoinRoomResponse(JoinRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, JOIN_ROOM_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeCreateRoomResponse(CreateRoomResponse res)
{
    std::vector<unsigned char> buffer;

    json j;
    j["status"] = res.status;

    pushToBuff(buffer, CREATE_ROOM_RESPONSE, j.dump());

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