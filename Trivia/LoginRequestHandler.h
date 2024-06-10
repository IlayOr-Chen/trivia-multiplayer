#pragma once
#include "IRequestHandler.h"
#include "RequestHandlerFactory.h"

class RequestHandlerFactory;

class LoginRequestHandler : public IRequestHandler
{
public:
	LoginRequestHandler(RequestHandlerFactory& factory);
	virtual bool isRequestRelevant(RequestInfo req) override;
	virtual RequestResult handleRequest(RequestInfo req) override;

	RequestResult signup(RequestInfo reqInfo);
	RequestResult login(RequestInfo reqInfo);

private:
	RequestHandlerFactory& m_handlerFactory;

};