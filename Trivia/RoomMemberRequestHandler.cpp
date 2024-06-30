#include "RoomMemberRequestHandler.h"

RoomMemberRequestHandler::RoomMemberRequestHandler(RequestHandlerFactory& factory, LoggedUser user, Room& room, RoomManager& roomManager, std::map<SOCKET, IRequestHandler*>& clients) : m_handlerFactory(factory), m_user(user), m_room(room), m_roomManager(roomManager), m_clients(clients) {}

bool RoomMemberRequestHandler::isRequestRelevant(RequestInfo req)
{
	return req.id == RequestId::LEAVE_ROOM || req.id == RequestId::GET_ROOM_STATE;
}

RequestResult RoomMemberRequestHandler::handleRequest(RequestInfo req, SOCKET socket)
{
	switch (req.id)
	{
	case RequestId::LEAVE_ROOM:
		return leaveRoom(req);
		break;
	case RequestId::GET_ROOM_STATE:
		return getRoomState(req);
		break;
	default:
		return RequestResult();
	}
}

RequestResult RoomMemberRequestHandler::leaveRoom(RequestInfo reqInfo)
{
	RequestResult reqResult;

	int code = this->m_room.removeUser(m_user);

	if (code == FAIL)
	{
		return errorResult("LeaveRoom failed", reqResult);
	}

	LeaveRoomResponse res;
	res.status = LEAVE_ROOM_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeLeaveRoomResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createMenuRequestHandler(m_user, m_clients);

	return reqResult;
}

RequestResult RoomMemberRequestHandler::getRoomState(RequestInfo reqInfo)
{
	RequestResult reqResult;

	GetRoomStateResponse res;
	res.status = GET_ROOM_STATE_RESPONSE;
	res.hasGameBegun = this->m_roomManager.getRoomState(this->m_room.getMetadataStats().id);
	res.players = this->m_room.getAllUsers();
	res.maxPlayers = this->m_room.getMetadataStats().maxPlayers;
	res.questionCount = this->m_room.getMetadataStats().numOfQuestionsInGame;
	res.answerTimeout = this->m_room.getMetadataStats().timePerQuestion;

	reqResult.response = JsonResponsePacketSerializer::serializeGetRoomStateResponse(res);
	reqResult.newHandler = this;

	return reqResult;
}

RequestResult RoomMemberRequestHandler::errorResult(std::string msg, RequestResult req)
{
	ErrorResponse res;
	res.message = msg;
	req.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
	req.newHandler = this;

	return req;
}
