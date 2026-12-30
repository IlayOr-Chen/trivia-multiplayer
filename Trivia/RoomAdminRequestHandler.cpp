#include "RoomAdminRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs a RoomAdminRequestHandler for the creator/host of @p roomId.
 * @param factory Reference to the RequestHandlerFactory.
 * @param user Room administrator session.
 * @param roomId Managed room identifier.
 * @param roomManager Reference to the shared RoomManager.
 */
RoomAdminRequestHandler::RoomAdminRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    unsigned int roomId,
    RoomManager& roomManager)
    : BaseRoomRequestHandler(factory, std::move(user), roomId, roomManager)
{
}

/**
 * @brief Checks whether the incoming request is CLOSE_ROOM, START_GAME, or GET_ROOM_STATE.
 * @param req Incoming parsed request envelope.
 * @return True if permitted for a room administrator; otherwise false.
 */
bool RoomAdminRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::CLOSE_ROOM ||
           req.id == RequestId::START_GAME ||
           req.id == RequestId::GET_ROOM_STATE;
}

/**
 * @brief Dispatches administrator lobby commands to closeRoom, startGame, or inherited getRoomState.
 * @param req Incoming request envelope.
 * @param socket Active client TCP socket handle.
 * @return RequestResult containing the serialized response and next state handler.
 */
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

/**
 * @brief Deletes the room from RoomManager and returns the administrator to MenuRequestHandler.
 *
 * Connected members detect room deletion on their next GET_ROOM_STATE poll and exit cleanly.
 *
 * @param reqInfo Incoming CLOSE_ROOM request envelope.
 * @return CloseRoomResponse + MenuRequestHandler on success, or ErrorResponse on failure.
 */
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

/**
 * @brief Creates a Game session for all current room players, activates the room, and enters gameplay.
 * @param reqInfo Incoming START_GAME request envelope.
 * @return StartGameResponse + GameRequestHandler on success, or ErrorResponse if room missing.
 */
RequestResult RoomAdminRequestHandler::startGame(const RequestInfo& /*reqInfo*/)
{
    RoomData metadata;
    std::vector<std::string> playerNames;
    if (!m_roomManager.getRoomSnapshot(m_roomId, metadata, playerNames))
    {
        return createErrorResult("Start game failed: room not found.");
    }

    // Create the Game BEFORE setting room active so polling members always find a ready Game instance.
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
