#include "RoomMemberRequestHandler.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

RoomMemberRequestHandler::RoomMemberRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    unsigned int roomId,
    RoomManager& roomManager)
    : BaseRoomRequestHandler(factory, std::move(user), roomId, roomManager)
{
}

bool RoomMemberRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LEAVE_ROOM || req.id == RequestId::GET_ROOM_STATE;
}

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

RequestResult RoomMemberRequestHandler::leaveRoom(const RequestInfo& /*reqInfo*/)
{
    // Remove user if room still exists; if admin already closed it, still cleanly return to menu.
    m_roomManager.removeUserFromRoom(m_roomId, m_user);

    LeaveRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeLeaveRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
    return reqResult;
}
