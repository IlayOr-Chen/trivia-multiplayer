#include "MenuRequestHandler.h"

MenuRequestHandler::MenuRequestHandler(RequestHandlerFactory& factory, LoggedUser user) : m_handlerFactory(factory), m_user(user) {}

bool MenuRequestHandler::isRequestRelevant(RequestInfo req)
{
	return false;
}

RequestResult MenuRequestHandler::handleRequest(RequestInfo req)
{
	return RequestResult();
}

