#pragma once
#include "IRequestHandler.h"
#include "RequestHandlerFactory.h"
#include "RoomManager.h"

class RequestHandlerFactory;

class RoomMemberRequestHandler : public IRequestHandler
{
public:
	RoomMemberRequestHandler(RequestHandlerFactory& factory, LoggedUser user, Room& room, RoomManager& roomManager, std::map<SOCKET, IRequestHandler*>& clients);
	virtual bool isRequestRelevant(RequestInfo req) override;
	virtual RequestResult handleRequest(RequestInfo req, SOCKET socket) override;

	RequestResult leaveRoom(RequestInfo reqInfo);
	RequestResult getRoomState(RequestInfo reqInfo);

private:
	RequestResult errorResult(std::string msg, RequestResult req);

	RequestHandlerFactory& m_handlerFactory;
	RoomManager& m_roomManager;

	Room& m_room;
	LoggedUser m_user;

	std::map<SOCKET, IRequestHandler*>& m_clients;

};