#pragma once
#include <iostream>
#include <vector>
#include <string>
#include "json.hpp"
#include "Responses.h"

#define DATA_LENGTH_BYTES 4
#define NUM_OF_BITS 8

using json = nlohmann::json;

class JsonResponsePacketSerializer
{
public: 
	static std::vector<unsigned char> serializeLoginResponse(LoginResponse res);
	static std::vector<unsigned char> serializeSignupResponse(SignupResponse res);
	static std::vector<unsigned char> serializeErrorResponse(ErrorResponse res);

private:
	template <typename T>
	static void convertToBinary(std::vector<unsigned char>& buff, const T numToConvert, const int numOfBits);
	static void pushToBuff(std::vector<unsigned char>& buff, const int code, const std::string jsonStr);
};