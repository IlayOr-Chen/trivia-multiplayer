#pragma once
#include "IRequestHandler.h"
#include "RequestHandlerFactory.h"

class RequestHandlerFactory;

class LoginRequestHandler : public IRequestHandler
{
public:
	LoginRequestHandler(RequestHandlerFactory& factory, std::map<SOCKET, IRequestHandler*>& clients);
	virtual bool isRequestRelevant(RequestInfo req) override;
	virtual RequestResult handleRequest(RequestInfo req, SOCKET socket) override;

	RequestResult signup(RequestInfo reqInfo);
	RequestResult login(RequestInfo reqInfo, SOCKET socket);

private:
	RequestHandlerFactory& m_handlerFactory;
	std::map<SOCKET, IRequestHandler*>& m_clients;
};