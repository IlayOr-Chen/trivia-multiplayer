#pragma once

#include "BaseRoomRequestHandler.h"

/**
 * @brief Request handler for a room administrator waiting in a lobby.
 *
 * Supports closing the room, starting the game, and polling room state.
 */
class RoomAdminRequestHandler : public BaseRoomRequestHandler
{
public:
    /**
     * @brief Constructs a RoomAdminRequestHandler.
     * @param factory Reference to the handler factory.
     * @param user Room administrator user.
     * @param roomId Identifier of the managed room.
     * @param roomManager Reference to the shared RoomManager.
     */
    RoomAdminRequestHandler(
        RequestHandlerFactory& factory,
        LoggedUser user,
        unsigned int roomId,
        RoomManager& roomManager);

    bool isRequestRelevant(const RequestInfo& req) override;
    RequestResult handleRequest(const RequestInfo& req, SOCKET socket) override;

private:
    /**
     * @brief Deletes the room and transitions the administrator back to the main menu.
     * @param reqInfo Incoming request metadata.
     * @return CloseRoomResponse paired with MenuRequestHandler.
     */
    RequestResult closeRoom(const RequestInfo& reqInfo);

    /**
     * @brief Activates the room and transitions the administrator into gameplay.
     * @param reqInfo Incoming request metadata.
     * @return StartGameResponse paired with the next state handler.
     */
    RequestResult startGame(const RequestInfo& reqInfo);
};
