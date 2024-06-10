#include "JsonResponsePacketSerializer.h"

std::vector<unsigned char> JsonResponsePacketSerializer::serializeLoginResponse(LoginResponse res)
{
    std::vector<unsigned char> buffer;

    // serializing - convert the Json content into a string
    json j;
    j["status"] = res.status;

    pushToBuff(buffer, LOGIN_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeSignupResponse(SignupResponse res)
{
    std::vector<unsigned char> buffer;

    // serializing - convert the Json content into a string
    json j;
    j["status"] = res.status;

    pushToBuff(buffer, SIGNUP_RESPONSE, j.dump());

    return buffer;
}

std::vector<unsigned char> JsonResponsePacketSerializer::serializeErrorResponse(ErrorResponse res)
{
    std::vector<unsigned char> buffer;

    // serializing - convert the Json content into a string
    json j;
    j["message"] = res.message;

    pushToBuff(buffer, ERROR_RESPONSE, j.dump());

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