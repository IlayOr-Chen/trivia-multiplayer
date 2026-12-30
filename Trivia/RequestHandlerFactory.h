#pragma once

#include "GameManager.h"
#include "GameRequestHandler.h"
#include "IDatabase.h"
#include "LoginManager.h"
#include "LoginRequestHandler.h"
#include "MenuRequestHandler.h"
#include "RoomAdminRequestHandler.h"
#include "RoomManager.h"
#include "RoomMemberRequestHandler.h"
#include "StatisticsManager.h"

/**
 * Factory responsible for instantiating state handlers and owning shared server managers.
 */
class RequestHandlerFactory
{
public:
    /**
     * Constructs the factory and initializes all managers with the given database.
     *
     * @param db Non-owning pointer to an opened IDataBase instance.
     */
    explicit RequestHandlerFactory(IDataBase* db);

    /**
     * Creates a new LoginRequestHandler instance.
     *
     * @return Newly allocated LoginRequestHandler owned by Communicator.
     */
    LoginRequestHandler* createLoginRequestHandler();

    /**
     * Creates a new MenuRequestHandler for an authenticated user.
     *
     * @param user Logged-in user session.
     * @return Newly allocated MenuRequestHandler owned by Communicator.
     */
    MenuRequestHandler* createMenuRequestHandler(const LoggedUser& user);

    /**
     * Creates a new RoomAdminRequestHandler for a room administrator.
     *
     * @param user Room administrator user.
     * @param roomId Managed room identifier.
     * @return Newly allocated RoomAdminRequestHandler owned by Communicator.
     */
    RoomAdminRequestHandler* createRoomAdminRequestHandler(const LoggedUser& user, unsigned int roomId);

    /**
     * Creates a new RoomMemberRequestHandler for a room participant.
     *
     * @param user Room participant user.
     * @param roomId Joined room identifier.
     * @return Newly allocated RoomMemberRequestHandler owned by Communicator.
     */
    RoomMemberRequestHandler* createRoomMemberRequestHandler(const LoggedUser& user, unsigned int roomId);

    /**
     * Creates a new GameRequestHandler for a player entering an active game (v4.0.0).
     *
     * @param user Participating player.
     * @param game Shared pointer to the active Game session.
     * @return Newly allocated GameRequestHandler owned by Communicator.
     */
    GameRequestHandler* createGameRequestHandler(const LoggedUser& user, std::shared_ptr<Game> game);

    /** Returns the shared LoginManager reference. */
    LoginManager& getLoginManager();

    /** Returns the shared StatisticsManager reference. */
    StatisticsManager& getStatisticsManager();

    /** Returns the shared RoomManager reference. */
    RoomManager& getRoomManager();

    /** Returns the shared GameManager reference (v4.0.0). */
    GameManager& getGameManager();

    /** Returns the underlying database interface pointer. */
    IDataBase* getDatabase() const;

private:
    IDataBase* m_database;
    LoginManager m_loginManager;
    RoomManager m_roomManager;
    StatisticsManager m_statisticsManager;
    GameManager m_gameManager;
};
