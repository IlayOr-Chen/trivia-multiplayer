#pragma once
#include "Requests.h"
#include <vector>
#include "json.hpp"

using json = nlohmann::json;


class JsonRequestPacketDeserializer
{
public:
	static std::string deserializePacket(const std::string& buffer);
	static LoginRequest deserializeLoginRequest(const std::vector<unsigned char>& Buffer);
	static SignUpRequest deserializeSignupRequest(const std::vector<unsigned char>& Buffer);
	static GetPlayersInRoomRequest deserializeGetPlayersRequest(const std::vector<unsigned char>& Buffer);
	static JoinRoomRequest deserializeJoinRoomRequest(const std::vector<unsigned char>& Buffer);
	static CreateRoomRequest deserializeCreateRoomRequest(const std::vector<unsigned char>& Buffer);
};

