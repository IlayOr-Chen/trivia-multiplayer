#pragma once

#include "JsonResponsePacketSerializer.h"
#include "JsonRequestPacketDeserializer.h"
#include "LoginManager.h"
#include "LoginRequestHandler.h"
#include "MenuRequestHandler.h"

class LoginRequestHandler;
class MenuRequestHandler;

class RequestHandlerFactory	
{
public:
	RequestHandlerFactory(IDataBase* db);
	MenuRequestHandler* createMenuRequestHandler(LoggedUser user);
	LoginRequestHandler* createLoginRequestHandler();
	LoginManager& getLoginManager();

private:
	IDataBase* m_database;
	LoginManager m_loginManager;

};