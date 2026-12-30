#pragma once

#include <string>
#include "IRequestHandler.h"
#include "LoginManager.h"
#include "RoomManager.h"

class RequestHandlerFactory;

/**
 * @brief Shared abstract base class for room lobby handlers (RoomAdmin and RoomMember).
 *
 * Eliminates code duplication for room-state querying and error response construction
 * without violating Liskov Substitution or Single Responsibility principles.
 */
class BaseRoomRequestHandler : public IRequestHandler
{
public:
    /**
     * @brief Constructs the base room handler bound to a room ID and user.
     * @param factory Reference to the handler factory.
     * @param user Authenticated user inside the room.
     * @param roomId Unique identifier of the room (stored by value to prevent dangling references).
     * @param roomManager Reference to the shared RoomManager.
     */
    BaseRoomRequestHandler(
        RequestHandlerFactory& factory,
        LoggedUser user,
        unsigned int roomId,
        RoomManager& roomManager);

    ~BaseRoomRequestHandler() override = default;

protected:
    /**
     * @brief Builds a GetRoomStateResponse snapshot or transitions out if the room was closed.
     * @param reqInfo Incoming request metadata.
     * @return RequestResult containing the room state or leave notification.
     */
    virtual RequestResult getRoomState(const RequestInfo& reqInfo);

    /**
     * @brief Creates an ErrorResponse keeping the client in its current state.
     * @param msg Human-readable error message.
     * @return RequestResult containing the serialized error and `this` as next handler.
     */
    RequestResult createErrorResult(const std::string& msg);

    RequestHandlerFactory& m_handlerFactory;
    RoomManager& m_roomManager;
    LoggedUser m_user;
    unsigned int m_roomId;
};
