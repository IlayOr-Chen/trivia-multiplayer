#include "RoomMemberRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs a RoomMemberRequestHandler for a non-admin player in @p roomId.
 * @param factory Reference to the RequestHandlerFactory.
 * @param user Participating player session.
 * @param roomId Joined room identifier.
 * @param roomManager Reference to the shared RoomManager.
 */
RoomMemberRequestHandler::RoomMemberRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    unsigned int roomId,
    RoomManager& roomManager)
    : BaseRoomRequestHandler(factory, std::move(user), roomId, roomManager)
{
}

/**
 * @brief Checks whether the incoming request is LEAVE_ROOM or GET_ROOM_STATE.
 * @param req Incoming parsed request envelope.
 * @return True if permitted for a room member; otherwise false.
 */
bool RoomMemberRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LEAVE_ROOM || req.id == RequestId::GET_ROOM_STATE;
}

/**
 * @brief Dispatches member lobby requests to leaveRoom or inherited getRoomState.
 * @param req Incoming request envelope.
 * @param socket Active client TCP socket handle.
 * @return RequestResult containing the serialized response and next state handler.
 */
RequestResult RoomMemberRequestHandler::handleRequest(const RequestInfo& req, SOCKET /*socket*/)
{
    switch (req.id)
    {
    case RequestId::LEAVE_ROOM:
        return leaveRoom(req);
    case RequestId::GET_ROOM_STATE:
        return getRoomState(req);
    default:
        return createErrorResult("Request is not relevant to RoomMemberRequestHandler.");
    }
}

/**
 * @brief Removes the member from the room and transitions back to MenuRequestHandler.
 * @param reqInfo Incoming LEAVE_ROOM request envelope.
 * @return LeaveRoomResponse paired with MenuRequestHandler.
 */
RequestResult RoomMemberRequestHandler::leaveRoom(const RequestInfo& /*reqInfo*/)
{
    // Remove user if room still exists; if admin already closed it, still return cleanly to menu.
    m_roomManager.removeUserFromRoom(m_roomId, m_user);

    LeaveRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeLeaveRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
    return reqResult;
}
