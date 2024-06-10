#pragma once
#include <string>
#include "RoomManager.h"
#include <vector>

enum ResponseCodes
{
	ERROR_RESPONSE = 250,
	LOGIN_RESPONSE = 201,
	SIGNUP_RESPONSE = 101,
	LOGOUT_RESPONSE = 11,
	GET_ROOMS_RESPONSE = 21,
	GET_PLAYERS_IN_ROOM_RESPONSE = 31,
	GET_HIGH_SCORE_RESPONSE = 41,
	GET_PERSONAL_STATS_RESPONSE = 51,
	JOIN_ROOM_RESPONSE = 61,
	CREATE_ROOM_RESPONSE = 71
};

struct LoginResponse
{
	unsigned char status;
} typedef LoginResponse;

struct SignupResponse
{
	unsigned char status;
} typedef SignupResponse;

struct ErrorResponse
{
	std::string message;
} typedef ErrorResponse;

// LogoutResponse
struct LogoutResponse
{
	unsigned char status;
} typedef LogoutResponse;

// GetRoomsResponse
struct GetRoomsResponse
{
	unsigned char status;
	std::vector<RoomData> rooms;
} typedef GetRoomsResponse;

// GetPlayersInRoomResponse
struct GetPlayersInRoomResponse
{
	unsigned char status;
	std::vector<std::string> players;
} typedef GetPlayersInRoomResponse;

// getHighScoreResponse
struct GetHighScoreResponse
{
	unsigned char status;
	std::vector<std::string> statistics;
} typedef getHighScoreResponse;

// getPersonalStatsResponse
struct GetPersonalStatsResponse
{
	unsigned char status;
	std::vector<std::string> statistics;
} typedef getPersonalStatsResponse;

// JoinRoomResponse
struct JoinRoomResponse
{
	unsigned char status;
} typedef JoinRoomResponse;

// CreateRoomResponse
struct CreateRoomResponse
{
	unsigned char status;
} typedef CreateRoomResponse;
