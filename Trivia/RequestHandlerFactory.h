#pragma once

#include "IDataBase.h"
#include "JsonResponsePacketSerializer.h"
#include "JsonRequestPacketDeserializer.h"
#include "LoginManager.h"
#include "LoginRequestHandler.h"
#include "MenuRequestHandler.h"
#include "RoomAdminRequestHandler.h"
#include "RoomMemberRequestHandler.h"
#include "StatisticsManager.h"
#include "RoomManager.h"

class LoginRequestHandler;
class MenuRequestHandler;
class RoomAdminRequestHandler;
class RoomMemberRequestHandler;

class RequestHandlerFactory	
{
public:
	RequestHandlerFactory(IDataBase* db);

	MenuRequestHandler* createMenuRequestHandler(LoggedUser user, std::map<SOCKET, IRequestHandler*>& clients);
	LoginRequestHandler* createLoginRequestHandler(std::map<SOCKET, IRequestHandler*>& clients);
	RoomAdminRequestHandler* createRoomAdminRequestHandler(LoggedUser user, Room& room, std::map<SOCKET, IRequestHandler*>& clients);
	RoomMemberRequestHandler* createRoomMemberRequestHandler(LoggedUser user, Room& room, std::map<SOCKET, IRequestHandler*>& clients);

	LoginManager& getLoginManager();
	StatisticsManager& getStatisticsManager();
	RoomManager& getRoomManager();

private:
	IDataBase* m_database;
	LoginManager m_loginManager;
	RoomManager m_roomManager;
	StatisticsManager m_StatisticsManager;
};