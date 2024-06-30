#include "JsonRequestPacketDeserializer.h"
#include <iostream>

std::string JsonRequestPacketDeserializer::deserializePacket(const std::string& buffer)
{
    const int NUM_OF_BITS = 8;
    std::string result;

    for (size_t i = 0; i < buffer.size(); i += NUM_OF_BITS)
    {
        std::string byte_str = buffer.substr(i, NUM_OF_BITS);
        int byte_value = std::stoi(byte_str, nullptr, 2);
        result += static_cast<char>(byte_value);
    }

    return result;
}

LoginRequest JsonRequestPacketDeserializer::deserializeLoginRequest(const std::vector<unsigned char>& Buffer)
{
    int i = 0;
    LoginRequest req;
    json j;
    
    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    req.username = j["username"];
    req.password = j["password"];

    return req;
}

SignUpRequest JsonRequestPacketDeserializer::deserializeSignupRequest(const std::vector<unsigned char>& Buffer)
{
    int i = 0;
    SignUpRequest req;
    json j;
    
    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    req.username = j["username"];
    req.password = j["password"];
    req.email = j["email"];

    return req;
}

GetPlayersInRoomRequest JsonRequestPacketDeserializer::deserializeGetPlayersRequest(const std::vector<unsigned char>& Buffer)
{
    int i = 0;
    GetPlayersInRoomRequest req;
    json j;

    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    req.roomId = j["roomId"];

    return req;
}

JoinRoomRequest JsonRequestPacketDeserializer::deserializeJoinRoomRequest(const std::vector<unsigned char>& Buffer)
{
    int i = 0;
    JoinRoomRequest req;
    json j;

    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    req.roomId = j["roomId"];

    return req;
}

CreateRoomRequest JsonRequestPacketDeserializer::deserializeCreateRoomRequest(const std::vector<unsigned char>& Buffer)
{
    int i = 0;
    CreateRoomRequest req;
    json j;

    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    req.roomName = j["roomName"];
    req.maxUsers = j["maxUsers"];
    req.questionCount = j["questionCount"];
    req.answerTimeout = j["answerTimeout"];

    return req;
}
