#include "MenuRequestHandler.h"

MenuRequestHandler::MenuRequestHandler(RequestHandlerFactory& factory, LoggedUser user, std::map<SOCKET, IRequestHandler*>& clients) : m_handlerFactory(factory), m_user(user), m_clients(clients) {}

bool MenuRequestHandler::isRequestRelevant(RequestInfo req)
{
	return req.id == RequestId::LOGOUT || req.id == RequestId::CREATE_ROOM || req.id == RequestId::JOIN_ROOM || req.id == RequestId::GET_ROOMS || req.id == RequestId::GET_PLAYERS_IN_ROOM || req.id == RequestId::GET_PERSONAL_STATS || req.id == RequestId::GET_HIGH_SCORE;
}

RequestResult MenuRequestHandler::handleRequest(RequestInfo req, SOCKET socket)
{
	switch (req.id)
	{
	case RequestId::LOGOUT:
		return logout(req);
		break;
	case RequestId::GET_ROOMS:
		return getRooms(req);
		break;
	case RequestId::GET_PLAYERS_IN_ROOM:
		return getPlayersInRoom(req);
		break;
	case RequestId::GET_PERSONAL_STATS:
		return getPersonalStats(req);
		break;
	case RequestId::GET_HIGH_SCORE:
		return getHighScore(req);
		break;
	case RequestId::JOIN_ROOM:
		return joinRoom(req);
		break;
	case RequestId::CREATE_ROOM:
		return createRoom(req);
		break;
	default:
		return RequestResult();
	}
}

RequestResult MenuRequestHandler::logout(RequestInfo reqInfo)
{
	RequestResult reqResult;

	int code = this->m_handlerFactory.getLoginManager().logout(m_user.getUserName()); 

	if (code == FAIL)
	{
		return errorResult("Logout failed", reqResult);
	}

	LogoutResponse res;
	res.status = LOGOUT_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeLogoutResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createLoginRequestHandler(m_clients); 

	return reqResult;
}

RequestResult MenuRequestHandler::getRooms(RequestInfo reqInfo)
{
	RequestResult reqResult;

	std::vector<RoomData> rooms = this->m_handlerFactory.getRoomManager().getRooms(); 

	GetRoomsResponse res;
	res.status = GET_ROOMS_RESPONSE;
	res.rooms = rooms;

	reqResult.response = JsonResponsePacketSerializer::serializeGetRoomsResponse(res);
	reqResult.newHandler = this; 

	return reqResult;
}

RequestResult MenuRequestHandler::getPlayersInRoom(RequestInfo reqInfo)
{
	RequestResult reqResult;

	GetPlayersInRoomRequest req = JsonRequestPacketDeserializer::deserializeGetPlayersRequest(reqInfo.buffer);
	std::vector<std::string> players = this->m_handlerFactory.getRoomManager().getRoom(req.roomId).getAllUsers();

	GetPlayersInRoomResponse res;
	res.status = GET_PLAYERS_IN_ROOM_RESPONSE;
	res.players = players;

	reqResult.response = JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(res);
	reqResult.newHandler = this;

	return reqResult;
}

RequestResult MenuRequestHandler::getPersonalStats(RequestInfo reqInfo)
{
	RequestResult reqResult;

	std::vector<std::string> stats = this->m_handlerFactory.getStatisticsManager().getUserStatistics(m_user.getUserName());

	GetPersonalStatsResponse res;
	res.status = GET_PERSONAL_STATS_RESPONSE;
	res.statistics = stats;

	reqResult.response = JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(res);
	reqResult.newHandler = this;

	return reqResult;
}

RequestResult MenuRequestHandler::getHighScore(RequestInfo reqInfo)
{
	RequestResult reqResult;
	std::vector<std::string> stats = this->m_handlerFactory.getStatisticsManager().getHighScore();

	GetHighScoreResponse res;
	res.status = GET_HIGH_SCORE_RESPONSE;
	res.statistics = stats;

	reqResult.response = JsonResponsePacketSerializer::serializeGetHighScoreResponse(res);
	reqResult.newHandler = this;

	return reqResult;
}

RequestResult MenuRequestHandler::joinRoom(RequestInfo reqInfo)
{
	RequestResult reqResult;

	JoinRoomRequest req = JsonRequestPacketDeserializer::deserializeJoinRoomRequest(reqInfo.buffer); 
	Room& room = this->m_handlerFactory.getRoomManager().getRoom(req.roomId);
	int code = room.addUser(m_user); 

	if (code == FAIL)
	{
		return errorResult("JoinRoom failed", reqResult);
	}

	JoinRoomResponse res;
	res.status = JOIN_ROOM_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeJoinRoomResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createRoomMemberRequestHandler(m_user, room, m_clients);

	return reqResult;
}

RequestResult MenuRequestHandler::createRoom(RequestInfo reqInfo)
{
	RequestResult reqResult;

	CreateRoomRequest req = JsonRequestPacketDeserializer::deserializeCreateRoomRequest(reqInfo.buffer); 

	RoomData roomData;
	roomData.id = 0;
	roomData.name = req.roomName;
	roomData.maxPlayers = req.maxUsers;
	roomData.numOfQuestionsInGame = req.questionCount;
	roomData.timePerQuestion = req.answerTimeout;
	roomData.isActive = false; 

	int roomId = this->m_handlerFactory.getRoomManager().createRoom(m_user, roomData); 

	if (roomId == FAIL)
	{
		return errorResult("CreateRoom failed", reqResult);
	}

	Room& room = this->m_handlerFactory.getRoomManager().getRoom(roomId);

	CreateRoomResponse res;
	res.status = CREATE_ROOM_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeCreateRoomResponse(res);
	reqResult.newHandler = this->m_handlerFactory.createRoomAdminRequestHandler(m_user, room, m_clients);

	return reqResult;
}


RequestResult MenuRequestHandler::errorResult(std::string msg, RequestResult req)
{
	ErrorResponse res;
	res.message = msg;
	req.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
	req.newHandler = this;

	return req;
}