#pragma once
#include <string>
#include <vector>
#include <ctime>
#include "IRequestHandler.h"
class IRequestHandler;

enum class RequestId
{
	LOGIN = 200,
	SIGNUP = 150,
	LOGOUT = 10,
	GET_ROOMS = 20,
	GET_PLAYERS_IN_ROOM = 30,
	GET_HIGH_SCORE = 40,
	GET_PERSONAL_STATS = 50,
	JOIN_ROOM = 60,
	CREATE_ROOM = 70,
	CLOSE_ROOM = 80,
	START_GAME = 90,
	GET_ROOM_STATE = 100,
	LEAVE_ROOM = 110
};

struct LoginRequest
{
	std::string username;
	std::string password;
} typedef LoginRequest;

struct SignUpRequest
{
	std::string username;
	std::string password;
	std::string email;
} typedef SignUpRequest;

struct GetPlayersInRoomRequest
{
	unsigned int roomId;
} typedef GetPlayersInRoomRequest;

struct JoinRoomRequest
{
	unsigned int roomId;
} typedef JoinRoomRequest;

struct CreateRoomRequest
{
	std::string roomName;
	unsigned int maxUsers;
	unsigned int questionCount;
	unsigned int answerTimeout;
} typedef CreateRoomRequest;

struct RequestResult
{
	std::vector<unsigned char> response;
	IRequestHandler* newHandler;
} typedef RequestResult;

struct RequestInfo
{
	RequestId id;
	std::time_t receivalTime;
	std::vector<unsigned char> buffer;

} typedef RequestInfo;
