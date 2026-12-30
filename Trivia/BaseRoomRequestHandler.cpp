#include "BaseRoomRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

BaseRoomRequestHandler::BaseRoomRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    unsigned int roomId,
    RoomManager& roomManager)
    : m_handlerFactory(factory),
      m_roomManager(roomManager),
      m_user(std::move(user)),
      m_roomId(roomId)
{
}

RequestResult BaseRoomRequestHandler::getRoomState(const RequestInfo& /*reqInfo*/)
{
    RequestResult reqResult;
    RoomData metadata;
    std::vector<std::string> players;

    // If the room was deleted by the admin, return LeaveRoomResponse and transition back to Menu.
    if (!m_roomManager.getRoomSnapshot(m_roomId, metadata, players))
    {
        LeaveRoomResponse leaveRes;
        leaveRes.status = Protocol::STATUS_OK;
        reqResult.response = JsonResponsePacketSerializer::serializeLeaveRoomResponse(leaveRes);
        reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
        return reqResult;
    }

    GetRoomStateResponse res;
    res.status = Protocol::STATUS_OK;
    res.roomName = metadata.name;
    res.hasGameBegun = metadata.isActive;
    res.players = std::move(players);
    res.maxPlayers = metadata.maxPlayers;
    res.questionCount = metadata.numOfQuestionsInGame;
    res.answerTimeout = metadata.timePerQuestion;

    reqResult.response = JsonResponsePacketSerializer::serializeGetRoomStateResponse(res);

    // If the admin started the match, transition polling room members directly into GameRequestHandler.
    if (metadata.isActive)
    {
        auto game = m_handlerFactory.getGameManager().getGame(m_roomId);
        if (game)
        {
            reqResult.newHandler = m_handlerFactory.createGameRequestHandler(m_user, std::move(game));
            return reqResult;
        }
    }

    reqResult.newHandler = this;
    return reqResult;
}

RequestResult BaseRoomRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
