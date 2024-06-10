#pragma once

#include <WinSock2.h>
#include <Windows.h>
#include <mutex>
#include <condition_variable>
#include <map>
#include "LoginRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "RequestHandlerFactory.h"
#include "IRequestHandler.h"

class Communicator
{
public:
	Communicator(RequestHandlerFactory& factory);
	~Communicator();

	void bindAndListen();

private:
	int bitsToInt(const std::string& bits);
	void startHandleRequests();
	void handleNewClient(SOCKET clientSocket);

	SOCKET _serverSocket;
	std::map<SOCKET, IRequestHandler*> m_clients;
	RequestHandlerFactory& m_handlerFactory;
};

