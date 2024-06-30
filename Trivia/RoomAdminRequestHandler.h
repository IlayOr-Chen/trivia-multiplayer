#pragma once
#include "IRequestHandler.h"
#include "RequestHandlerFactory.h"
#include "RoomManager.h"

class RequestHandlerFactory;

class RoomAdminRequestHandler : public IRequestHandler
{
public:
	RoomAdminRequestHandler(RequestHandlerFactory& factory, LoggedUser user, Room& room, RoomManager& roomManager, std::map<SOCKET, IRequestHandler*>& clients);
	virtual bool isRequestRelevant(RequestInfo req) override;
	virtual RequestResult handleRequest(RequestInfo req, SOCKET socket) override;

	RequestResult closeRoom(RequestInfo reqInfo);
	RequestResult startGame(RequestInfo reqInfo);
	RequestResult getRoomState(RequestInfo reqInfo);

private:
	static void sendResponse(SOCKET socket, std::vector<unsigned char> res);
	RequestResult errorResult(std::string msg, RequestResult req);

	RequestHandlerFactory& m_handlerFactory;
	RoomManager& m_roomManager;

	Room& m_room;
	LoggedUser m_user;

	std::map<SOCKET, IRequestHandler*>& m_clients;

};