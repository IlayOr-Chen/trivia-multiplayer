#pragma once
#include <string>

enum ResponseCodes
{
	ERROR_RESPONSE = 250,
	LOGIN_RESPONSE = 201,
	SIGNUP_RESPONSE = 101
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