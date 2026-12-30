#pragma once

#include "BaseRoomRequestHandler.h"

/**
 * @brief Request handler for a non-admin player waiting inside a room lobby.
 *
 * Supports leaving the room and polling room state (including auto-exit on admin close).
 */
class RoomMemberRequestHandler : public BaseRoomRequestHandler
{
public:
    /**
     * @brief Constructs a RoomMemberRequestHandler.
     * @param factory Reference to the handler factory.
     * @param user Room member user.
     * @param roomId Identifier of the joined room.
     * @param roomManager Reference to the shared RoomManager.
     */
    RoomMemberRequestHandler(
        RequestHandlerFactory& factory,
        LoggedUser user,
        unsigned int roomId,
        RoomManager& roomManager);

    bool isRequestRelevant(const RequestInfo& req) override;
    RequestResult handleRequest(const RequestInfo& req, SOCKET socket) override;

private:
    /**
     * @brief Removes the player from the room and returns them to the main menu.
     * @param reqInfo Incoming request metadata.
     * @return LeaveRoomResponse paired with MenuRequestHandler.
     */
    RequestResult leaveRoom(const RequestInfo& reqInfo);
};
