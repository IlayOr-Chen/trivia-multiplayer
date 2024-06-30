#include "RoomAdminRequestHandler.h"

RoomAdminRequestHandler::RoomAdminRequestHandler(RequestHandlerFactory& factory, LoggedUser user, Room& room, RoomManager& roomManager, std::map<SOCKET, IRequestHandler*>& clients) : m_handlerFactory(factory), m_user(user), m_room(room), m_roomManager(roomManager), m_clients(clients) {}

bool RoomAdminRequestHandler::isRequestRelevant(RequestInfo req)
{
	return req.id == RequestId::CLOSE_ROOM || req.id == RequestId::START_GAME || req.id == RequestId::GET_ROOM_STATE;
}

RequestResult RoomAdminRequestHandler::handleRequest(RequestInfo req, SOCKET socket)
{
	switch (req.id)
	{
	case RequestId::CLOSE_ROOM:
		return closeRoom(req);
		break;
	case RequestId::START_GAME:
		return startGame(req);
		break;
	case RequestId::GET_ROOM_STATE:
		return getRoomState(req);
		break;
	default:
		return RequestResult();
	}
}

RequestResult RoomAdminRequestHandler::closeRoom(RequestInfo reqInfo)
{
	RequestResult reqResult;
	int i = 0;

	std::vector<LoggedUser> users = this->m_room.getLoggedUsers();
	
	for (i = 0; i < users.size(); i++)
	{
		if (users[i] != m_user)
		{
			LeaveRoomResponse res;
			res.status = LEAVE_ROOM_RESPONSE;

			std::vector<unsigned char> serialized_res = JsonResponsePacketSerializer::serializeLeaveRoomResponse(res);
			m_clients[users[i].getSocket()] = this->m_handlerFactory.createMenuRequestHandler(users[i], m_clients);
			sendResponse(users[i].getSocket(), serialized_res);
		}
	}

	int code = this->m_roomManager.deleteRoom(this->m_room.getMetadataStats().id);

	if (code == FAIL)
	{
		return errorResult("CloseRoom failed", reqResult);
	}

	CloseRoomResponse res;
	res.status = CLOSE_ROOM_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeCloseRoomResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createMenuRequestHandler(m_user, m_clients);

	return reqResult;
}

RequestResult RoomAdminRequestHandler::startGame(RequestInfo reqInfo)
{
	RequestResult reqResult;
	int i = 0;

	std::vector<LoggedUser> users = this->m_room.getLoggedUsers();

	for (i = 0; i < users.size(); i++)
	{
		if (users[i] != m_user)
		{
			// change the handle of each user to gameHandle
			StartGameResponse res;
			res.status = START_GAME_RESPONSE;

			std::vector<unsigned char> serialized_res = JsonResponsePacketSerializer::serializeStartGameResponse(res);
			m_clients[users[i].getSocket()] = this->m_handlerFactory.createMenuRequestHandler(users[i], m_clients); // gameHandler
			sendResponse(users[i].getSocket(), serialized_res);
		}
	}

	this->m_room.setActive(true);

	StartGameResponse res;
	res.status = START_GAME_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeStartGameResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createMenuRequestHandler(m_user, m_clients); //////////// gameHandler

	return reqResult;
}

RequestResult RoomAdminRequestHandler::getRoomState(RequestInfo reqInfo)
{
	RequestResult reqResult;

	if (m_room.getRoomId() == -1)
	{
		return errorResult("getRoomState failed", reqResult);
	}

	GetRoomStateResponse res;

	res.status = GET_ROOM_STATE_RESPONSE;
	res.roomName = this->m_room.getName();
	res.hasGameBegun = this->m_roomManager.getRoomState(this->m_room.getMetadataStats().id);
	res.players = this->m_room.getAllUsers();
	res.maxPlayers = this->m_room.getMetadataStats().maxPlayers;
	res.questionCount = this->m_room.getMetadataStats().numOfQuestionsInGame;
	res.answerTimeout = this->m_room.getMetadataStats().timePerQuestion;

	reqResult.response = JsonResponsePacketSerializer::serializeGetRoomStateResponse(res);
	reqResult.newHandler = this;

	return reqResult;
}

void RoomAdminRequestHandler::sendResponse(SOCKET socket, std::vector<unsigned char> res)
{
	if (send(socket, reinterpret_cast<char*>(res.data()), int(res.size()), 0) == INVALID_SOCKET)
	{
		throw std::exception("Error while sending message to client");
	}
}

RequestResult RoomAdminRequestHandler::errorResult(std::string msg, RequestResult req)
{
	ErrorResponse res;
	res.message = msg;
	req.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
	req.newHandler = this;

	return req;
}

