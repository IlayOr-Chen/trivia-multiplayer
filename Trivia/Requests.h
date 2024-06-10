#pragma once
#include <string>
#include <vector>
#include <ctime>
#include "IRequestHandler.h"
class IRequestHandler;

enum class RequestId
{
	LogIn = 200,
	SignUp = 100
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
