#include "RequestHandlerFactory.h"

/**
 * @brief Initializes the factory and constructs all shared managers backed by @p db.
 * @param db Non-owning pointer to an opened IDataBase instance.
 */
RequestHandlerFactory::RequestHandlerFactory(IDataBase* db)
    : m_database(db),
      m_loginManager(db),
      m_roomManager(),
      m_statisticsManager(db),
      m_gameManager(db)
{
}

/**
 * @brief Allocates a new LoginRequestHandler for an unauthenticated connection.
 * @return Heap-allocated LoginRequestHandler owned by Communicator.
 */
LoginRequestHandler* RequestHandlerFactory::createLoginRequestHandler()
{
    return new LoginRequestHandler(*this);
}

/**
 * @brief Allocates a new MenuRequestHandler for a logged-in user.
 * @param user Authenticated user session.
 * @return Heap-allocated MenuRequestHandler owned by Communicator.
 */
MenuRequestHandler* RequestHandlerFactory::createMenuRequestHandler(const LoggedUser& user)
{
    return new MenuRequestHandler(*this, user);
}

/**
 * @brief Allocates a new RoomAdminRequestHandler for a room host.
 * @param user Authenticated room administrator.
 * @param roomId Identifier of the created room.
 * @return Heap-allocated RoomAdminRequestHandler owned by Communicator.
 */
RoomAdminRequestHandler* RequestHandlerFactory::createRoomAdminRequestHandler(
    const LoggedUser& user,
    unsigned int roomId)
{
    return new RoomAdminRequestHandler(*this, user, roomId, m_roomManager);
}

/**
 * @brief Allocates a new RoomMemberRequestHandler for a non-admin room participant.
 * @param user Authenticated room participant.
 * @param roomId Identifier of the joined room.
 * @return Heap-allocated RoomMemberRequestHandler owned by Communicator.
 */
RoomMemberRequestHandler* RequestHandlerFactory::createRoomMemberRequestHandler(
    const LoggedUser& user,
    unsigned int roomId)
{
    return new RoomMemberRequestHandler(*this, user, roomId, m_roomManager);
}

/**
 * @brief Allocates a new GameRequestHandler for a player entering an active match.
 * @param user Authenticated participant.
 * @param game Shared pointer to the active Game session.
 * @return Heap-allocated GameRequestHandler owned by Communicator.
 */
GameRequestHandler* RequestHandlerFactory::createGameRequestHandler(
    const LoggedUser& user,
    std::shared_ptr<Game> game)
{
    return new GameRequestHandler(*this, user, std::move(game), m_gameManager);
}

/**
 * @brief Returns a reference to the shared LoginManager.
 * @return Reference to m_loginManager.
 */
LoginManager& RequestHandlerFactory::getLoginManager()
{
    return m_loginManager;
}

/**
 * @brief Returns a reference to the shared StatisticsManager.
 * @return Reference to m_statisticsManager.
 */
StatisticsManager& RequestHandlerFactory::getStatisticsManager()
{
    return m_statisticsManager;
}

/**
 * @brief Returns a reference to the shared RoomManager.
 * @return Reference to m_roomManager.
 */
RoomManager& RequestHandlerFactory::getRoomManager()
{
    return m_roomManager;
}

/**
 * @brief Returns a reference to the shared GameManager.
 * @return Reference to m_gameManager.
 */
GameManager& RequestHandlerFactory::getGameManager()
{
    return m_gameManager;
}

/**
 * @brief Returns the underlying abstract database interface pointer.
 * @return Non-owning IDataBase* pointer.
 */
IDataBase* RequestHandlerFactory::getDatabase() const
{
    return m_database;
}
