#include "RoomAdminRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

RoomAdminRequestHandler::RoomAdminRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    unsigned int roomId,
    RoomManager& roomManager)
    : BaseRoomRequestHandler(factory, std::move(user), roomId, roomManager)
{
}

bool RoomAdminRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::CLOSE_ROOM ||
           req.id == RequestId::START_GAME ||
           req.id == RequestId::GET_ROOM_STATE;
}

RequestResult RoomAdminRequestHandler::handleRequest(const RequestInfo& req, SOCKET /*socket*/)
{
    switch (req.id)
    {
    case RequestId::CLOSE_ROOM:
        return closeRoom(req);
    case RequestId::START_GAME:
        return startGame(req);
    case RequestId::GET_ROOM_STATE:
        return getRoomState(req);
    default:
        return createErrorResult("Request is not relevant to RoomAdminRequestHandler.");
    }
}

RequestResult RoomAdminRequestHandler::closeRoom(const RequestInfo& /*reqInfo*/)
{
    const int code = m_roomManager.deleteRoom(m_roomId);
    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        return createErrorResult("Close room failed.");
    }

    CloseRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeCloseRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
    return reqResult;
}

RequestResult RoomAdminRequestHandler::startGame(const RequestInfo& /*reqInfo*/)
{
    RoomData metadata;
    std::vector<std::string> playerNames;
    if (!m_roomManager.getRoomSnapshot(m_roomId, metadata, playerNames))
    {
        return createErrorResult("Start game failed: room not found.");
    }

    const std::vector<LoggedUser> players = m_roomManager.getRoomLoggedUsers(m_roomId);
    auto game = m_handlerFactory.getGameManager().createGame(
        m_roomId,
        players,
        metadata.numOfQuestionsInGame,
        metadata.timePerQuestion);

    m_roomManager.setRoomActive(m_roomId, true);

    StartGameResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeStartGameResponse(res);
    reqResult.newHandler = m_handlerFactory.createGameRequestHandler(m_user, std::move(game));
    return reqResult;
}
