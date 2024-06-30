#pragma once

#include <WinSock2.h>
#include "Requests.h"

struct RequestResult;
struct RequestInfo;

class IRequestHandler
{
public:
	virtual bool isRequestRelevant(RequestInfo req) = 0;
	virtual RequestResult handleRequest(RequestInfo req, SOCKET socket) = 0;
};