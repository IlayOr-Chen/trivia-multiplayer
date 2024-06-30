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
	static std::vector<unsigned char> serializeLoginResponse(const LoginResponse res);
	static std::vector<unsigned char> serializeSignupResponse(const SignupResponse res);
	static std::vector<unsigned char> serializeErrorResponse(const ErrorResponse res);

	static std::vector<unsigned char> serializeLogoutResponse(const LogoutResponse res);
	static std::vector<unsigned char> serializeGetRoomsResponse(const GetRoomsResponse res);
	static std::vector<unsigned char> serializeGetPlayersInRoomResponse(const GetPlayersInRoomResponse res);
	static std::vector<unsigned char> serializeGetHighScoreResponse(const GetHighScoreResponse res);
	static std::vector<unsigned char> serializeGetPersonalStatsResponse(const GetPersonalStatsResponse res);
	static std::vector<unsigned char> serializeJoinRoomResponse(const JoinRoomResponse res);
	static std::vector<unsigned char> serializeCreateRoomResponse(const CreateRoomResponse res);
	static std::vector<unsigned char> serializeCloseRoomResponse(const CloseRoomResponse res);
	static std::vector<unsigned char> serializeStartGameResponse(const StartGameResponse res);
	static std::vector<unsigned char> serializeGetRoomStateResponse(const GetRoomStateResponse res);
	static std::vector<unsigned char> serializeLeaveRoomResponse(const LeaveRoomResponse res);

private:
	template <typename T>
	static void convertToBinary(std::vector<unsigned char>& buff, const T numToConvert, const int numOfBits);
	static void pushToBuff(std::vector<unsigned char>& buff, const int code, const std::string jsonStr);
};
