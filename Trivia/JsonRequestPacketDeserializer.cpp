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

LoginRequest JsonRequestPacketDeserializer::deserializeLoginRequest(std::vector<unsigned char> Buffer)
{
    int i = 0;
    LoginRequest login;
    json j;
    
    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    login.username = j["username"];
    login.password = j["password"];

    return login;
}

SignUpRequest JsonRequestPacketDeserializer::deserializeSignupRequest(std::vector<unsigned char> Buffer)
{
    int i = 0;
    SignUpRequest signup;
    json j;
    
    std::string data = "";
    for (i = 0; i < Buffer.size(); i++)
    {
        data += Buffer[i];
    }
    data = deserializePacket(data);

    j = json::parse(data);
    signup.username = j["username"];
    signup.password = j["password"];
    signup.email = j["email"];

    return signup;
}
