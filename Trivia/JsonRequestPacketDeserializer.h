#pragma once
#include "Requests.h"
#include <vector>
#include "json.hpp"

using json = nlohmann::json;


class JsonRequestPacketDeserializer
{
public:
	static std::string deserializePacket(const std::string& buffer);
	static LoginRequest deserializeLoginRequest(std::vector<unsigned char> Buffer);
	static SignUpRequest deserializeSignupRequest(std::vector<unsigned char> Buffer);
	static GetPlayersInRoomRequest deserializeGetPlayersRequest(std::vector<unsigned char> Buffer);
	static JoinRoomRequest deserializeJoinRoomRequest(std::vector<unsigned char> Buffer);
	static CreateRoomRequest deserializeCreateRoomRequest(std::vector<unsigned char> Buffer);
};

