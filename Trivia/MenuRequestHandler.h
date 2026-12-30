#pragma once

#include <string>
#include "IRequestHandler.h"
#include "LoginManager.h"

class RequestHandlerFactory;

/**
 * @brief Request handler for authenticated users navigating the main menu.
 *
 * Supports logout, browsing/creating/joining rooms, and viewing personal/global statistics.
 */
class MenuRequestHandler : public IRequestHandler
{
public:
    /**
     * @brief Constructs a MenuRequestHandler bound to a logged-in user.
     * @param factory Reference to the handler factory.
     * @param user Authenticated user session.
     */
    MenuRequestHandler(RequestHandlerFactory& factory, LoggedUser user);

    bool isRequestRelevant(const RequestInfo& req) override;
    RequestResult handleRequest(const RequestInfo& req, SOCKET socket) override;

private:
    /** @brief Logs out the user and transitions back to LoginRequestHandler. */
    RequestResult logout(const RequestInfo& reqInfo);

    /** @brief Lists all currently open public rooms. */
    RequestResult getRooms(const RequestInfo& reqInfo);

    /** @brief Lists all player usernames currently inside a requested room. */
    RequestResult getPlayersInRoom(const RequestInfo& reqInfo);

    /** @brief Retrieves personal gameplay statistics for the current user. */
    RequestResult getPersonalStats(const RequestInfo& reqInfo);

    /** @brief Retrieves top global high scores. */
    RequestResult getHighScore(const RequestInfo& reqInfo);

    /** @brief Adds the user to a room and transitions to RoomMemberRequestHandler. */
    RequestResult joinRoom(const RequestInfo& reqInfo);

    /** @brief Creates a new room and transitions to RoomAdminRequestHandler. */
    RequestResult createRoom(const RequestInfo& reqInfo);

    /** @brief Inserts a custom multiple-choice trivia question into the database (v4.0.1 bonus). */
    RequestResult addQuestion(const RequestInfo& reqInfo);

    /** @brief Enters or creates a 1v1 Head-to-Head matchmaking lobby (v4.0.1 bonus). */
    RequestResult joinHeadToHead(const RequestInfo& reqInfo);

    /** @brief Creates an ErrorResponse keeping the client on MenuRequestHandler. */
    RequestResult createErrorResult(const std::string& msg);

    RequestHandlerFactory& m_handlerFactory;
    LoggedUser m_user;
};
