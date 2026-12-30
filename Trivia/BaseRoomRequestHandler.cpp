#include "BaseRoomRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs the shared lobby handler storing roomId by value to prevent dangling room references.
 * @param factory Reference to the RequestHandlerFactory.
 * @param user Authenticated player inside the room.
 * @param roomId Numeric room identifier.
 * @param roomManager Reference to the shared RoomManager.
 */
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

/**
 * @brief Polls live room state and triggers clean state transitions on room closure or match start.
 *
 * - If the room was deleted by its administrator: returns LeaveRoomResponse + MenuRequestHandler.
 * - If the room became active (match started): returns GetRoomStateResponse (hasGameBegun=true)
 *   + GameRequestHandler so members transition seamlessly without cross-thread socket writes.
 * - Otherwise: returns current lobby snapshot and stays in the current handler.
 *
 * @param reqInfo Incoming GET_ROOM_STATE request envelope.
 * @return RequestResult containing the response frame and next state handler.
 */
RequestResult BaseRoomRequestHandler::getRoomState(const RequestInfo& /*reqInfo*/)
{
    RequestResult reqResult;
    RoomData metadata;
    std::vector<std::string> players;

    // Room deletion signals that the administrator closed the lobby.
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

    // Automatically transition polling room members into GameRequestHandler once the game starts.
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

/**
 * @brief Helper building an ErrorResponse while keeping the client in its current lobby state.
 * @param msg Descriptive error message.
 * @return RequestResult containing the serialized ErrorResponse and `this`.
 */
RequestResult BaseRoomRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
