#pragma once
#include <string>
#include "RoomManager.h"
#include <vector>

enum ResponseCodes
{
	ERROR_RESPONSE = 250,
	LOGIN_RESPONSE = 201,
	SIGNUP_RESPONSE = 151,
	LOGOUT_RESPONSE = 11,
	GET_ROOMS_RESPONSE = 21,
	GET_PLAYERS_IN_ROOM_RESPONSE = 31,
	GET_HIGH_SCORE_RESPONSE = 41,
	GET_PERSONAL_STATS_RESPONSE = 51,
	JOIN_ROOM_RESPONSE = 61,
	CREATE_ROOM_RESPONSE = 71,
	CLOSE_ROOM_RESPONSE = 81,
	START_GAME_RESPONSE = 91,
	GET_ROOM_STATE_RESPONSE = 101,
	LEAVE_ROOM_RESPONSE = 111
};

struct LoginResponse
{
	unsigned int status;
} typedef LoginResponse;

struct SignupResponse
{
	unsigned int status;
} typedef SignupResponse;

struct ErrorResponse
{
	std::string message;
} typedef ErrorResponse;

// LogoutResponse
struct LogoutResponse
{
	unsigned int status;
} typedef LogoutResponse;

// GetRoomsResponse
struct GetRoomsResponse
{
	unsigned int status;
	std::vector<RoomData> rooms;
} typedef GetRoomsResponse;

// GetPlayersInRoomResponse
struct GetPlayersInRoomResponse
{
	unsigned int status;
	std::vector<std::string> players;
} typedef GetPlayersInRoomResponse;

// getHighScoreResponse
struct GetHighScoreResponse
{
	unsigned int status;
	std::vector<std::string> statistics;
} typedef getHighScoreResponse;

// getPersonalStatsResponse
struct GetPersonalStatsResponse
{
	unsigned int status;
	std::vector<std::string> statistics;
} typedef getPersonalStatsResponse;

// JoinRoomResponse
struct JoinRoomResponse
{
	unsigned int status;
} typedef JoinRoomResponse;

// CreateRoomResponse
struct CreateRoomResponse
{
	unsigned int status;
} typedef CreateRoomResponse;

// CloseRoomResponse
struct CloseRoomResponse
{
	unsigned int status;
} typedef CloseRoomResponse;

// StartGameResponse
struct StartGameResponse
{
	unsigned int status;
} typedef StartGameResponse;

// GetRoomStateResponse
struct GetRoomStateResponse
{
	unsigned int status;
	std::string roomName;
	bool hasGameBegun;
	std::vector<std::string> players;
	unsigned int maxPlayers;
	unsigned int questionCount;
	unsigned int answerTimeout;
} typedef GetRoomStateResponse;

// LeaveRoomResponse
struct LeaveRoomResponse
{
	unsigned int status;
} typedef LeaveRoomResponse;
