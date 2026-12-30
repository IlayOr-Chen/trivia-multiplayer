#include "MenuRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

MenuRequestHandler::MenuRequestHandler(RequestHandlerFactory& factory, LoggedUser user)
    : m_handlerFactory(factory), m_user(std::move(user))
{
}

bool MenuRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LOGOUT ||
           req.id == RequestId::CREATE_ROOM ||
           req.id == RequestId::JOIN_ROOM ||
           req.id == RequestId::GET_ROOMS ||
           req.id == RequestId::GET_PLAYERS_IN_ROOM ||
           req.id == RequestId::GET_PERSONAL_STATS ||
           req.id == RequestId::GET_HIGH_SCORE ||
           req.id == RequestId::ADD_QUESTION ||
           req.id == RequestId::JOIN_HEAD_TO_HEAD;
}

RequestResult MenuRequestHandler::handleRequest(const RequestInfo& req, SOCKET /*socket*/)
{
    switch (req.id)
    {
    case RequestId::LOGOUT:
        return logout(req);
    case RequestId::GET_ROOMS:
        return getRooms(req);
    case RequestId::GET_PLAYERS_IN_ROOM:
        return getPlayersInRoom(req);
    case RequestId::GET_PERSONAL_STATS:
        return getPersonalStats(req);
    case RequestId::GET_HIGH_SCORE:
        return getHighScore(req);
    case RequestId::JOIN_ROOM:
        return joinRoom(req);
    case RequestId::CREATE_ROOM:
        return createRoom(req);
    case RequestId::ADD_QUESTION:
        return addQuestion(req);
    case RequestId::JOIN_HEAD_TO_HEAD:
        return joinHeadToHead(req);
    default:
        return createErrorResult("Request is not relevant to MenuRequestHandler.");
    }
}

RequestResult MenuRequestHandler::logout(const RequestInfo& /*reqInfo*/)
{
    const int code = m_handlerFactory.getLoginManager().logout(m_user.getUserName());
    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        return createErrorResult("Logout failed.");
    }

    LogoutResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeLogoutResponse(res);
    reqResult.newHandler = m_handlerFactory.createLoginRequestHandler();
    return reqResult;
}

RequestResult MenuRequestHandler::getRooms(const RequestInfo& /*reqInfo*/)
{
    GetRoomsResponse res;
    res.status = Protocol::STATUS_OK;
    res.rooms = m_handlerFactory.getRoomManager().getRooms();

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetRoomsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

RequestResult MenuRequestHandler::getPlayersInRoom(const RequestInfo& reqInfo)
{
    const GetPlayersInRoomRequest req = JsonRequestPacketDeserializer::deserializeGetPlayersRequest(reqInfo.buffer);
    RoomData meta;
    std::vector<std::string> players;

    if (!m_handlerFactory.getRoomManager().getRoomSnapshot(req.roomId, meta, players))
    {
        return createErrorResult("Requested room does not exist.");
    }

    GetPlayersInRoomResponse res;
    res.status = Protocol::STATUS_OK;
    res.players = std::move(players);

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

RequestResult MenuRequestHandler::getPersonalStats(const RequestInfo& /*reqInfo*/)
{
    GetPersonalStatsResponse res;
    res.status = Protocol::STATUS_OK;
    res.statistics = m_handlerFactory.getStatisticsManager().getUserStatistics(m_user.getUserName());

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

RequestResult MenuRequestHandler::getHighScore(const RequestInfo& /*reqInfo*/)
{
    GetHighScoreResponse res;
    res.status = Protocol::STATUS_OK;
    res.statistics = m_handlerFactory.getStatisticsManager().getHighScore();

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetHighScoreResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

RequestResult MenuRequestHandler::joinRoom(const RequestInfo& reqInfo)
{
    const JoinRoomRequest req = JsonRequestPacketDeserializer::deserializeJoinRoomRequest(reqInfo.buffer);
    const int code = m_handlerFactory.getRoomManager().addUserToRoom(req.roomId, m_user);

    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        return createErrorResult("Unable to join room (room may be full, active, or closed).");
    }

    JoinRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeJoinRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createRoomMemberRequestHandler(m_user, req.roomId);
    return reqResult;
}

RequestResult MenuRequestHandler::createRoom(const RequestInfo& reqInfo)
{
    const CreateRoomRequest req = JsonRequestPacketDeserializer::deserializeCreateRoomRequest(reqInfo.buffer);

    RoomData roomData;
    roomData.name = req.roomName;
    roomData.maxPlayers = req.maxUsers;
    roomData.numOfQuestionsInGame = req.questionCount;
    roomData.timePerQuestion = req.answerTimeout;
    roomData.isActive = false;

    const unsigned int roomId = m_handlerFactory.getRoomManager().createRoom(m_user, roomData);
    if (roomId == Protocol::INVALID_ROOM_ID)
    {
        return createErrorResult("Invalid room configuration (check player count, question count, and timeout bounds).");
    }

    CreateRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeCreateRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createRoomAdminRequestHandler(m_user, roomId);
    return reqResult;
}

RequestResult MenuRequestHandler::addQuestion(const RequestInfo& reqInfo)
{
    const AddQuestionRequest req = JsonRequestPacketDeserializer::deserializeAddQuestionRequest(reqInfo.buffer);

    if (req.question.empty() || req.correctAnswer.empty() ||
        req.wrongAnswer1.empty() || req.wrongAnswer2.empty() || req.wrongAnswer3.empty())
    {
        return createErrorResult("All question and answer fields must be non-empty.");
    }

    const bool inserted = m_handlerFactory.getDatabase()->addQuestion(
        req.question,
        req.correctAnswer,
        req.wrongAnswer1,
        req.wrongAnswer2,
        req.wrongAnswer3);

    if (!inserted)
    {
        return createErrorResult("Failed to save question to database.");
    }

    AddQuestionResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeAddQuestionResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

RequestResult MenuRequestHandler::joinHeadToHead(const RequestInfo& /*reqInfo*/)
{
    bool isAdmin = false;
    const unsigned int roomId = m_handlerFactory.getRoomManager().joinOrCreateHeadToHeadRoom(m_user, isAdmin);
    if (roomId == Protocol::INVALID_ROOM_ID)
    {
        return createErrorResult("Unable to enter Head-to-Head matchmaking.");
    }

    JoinHeadToHeadResponse res;
    res.status = Protocol::STATUS_OK;
    res.roomId = roomId;
    res.isAdmin = isAdmin;
    res.isMatched = !isAdmin;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeJoinHeadToHeadResponse(res);
    reqResult.newHandler = isAdmin
        ? static_cast<IRequestHandler*>(m_handlerFactory.createRoomAdminRequestHandler(m_user, roomId))
        : static_cast<IRequestHandler*>(m_handlerFactory.createRoomMemberRequestHandler(m_user, roomId));
    return reqResult;
}

RequestResult MenuRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
