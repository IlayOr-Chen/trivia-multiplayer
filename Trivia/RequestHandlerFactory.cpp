#include "RequestHandlerFactory.h"

RequestHandlerFactory::RequestHandlerFactory(IDataBase* db)
    : m_database(db),
      m_loginManager(db),
      m_roomManager(),
      m_statisticsManager(db),
      m_gameManager(db)
{
}

LoginRequestHandler* RequestHandlerFactory::createLoginRequestHandler()
{
    return new LoginRequestHandler(*this);
}

MenuRequestHandler* RequestHandlerFactory::createMenuRequestHandler(const LoggedUser& user)
{
    return new MenuRequestHandler(*this, user);
}

RoomAdminRequestHandler* RequestHandlerFactory::createRoomAdminRequestHandler(
    const LoggedUser& user,
    unsigned int roomId)
{
    return new RoomAdminRequestHandler(*this, user, roomId, m_roomManager);
}

RoomMemberRequestHandler* RequestHandlerFactory::createRoomMemberRequestHandler(
    const LoggedUser& user,
    unsigned int roomId)
{
    return new RoomMemberRequestHandler(*this, user, roomId, m_roomManager);
}

GameRequestHandler* RequestHandlerFactory::createGameRequestHandler(
    const LoggedUser& user,
    std::shared_ptr<Game> game)
{
    return new GameRequestHandler(*this, user, std::move(game), m_gameManager);
}

LoginManager& RequestHandlerFactory::getLoginManager()
{
    return m_loginManager;
}

StatisticsManager& RequestHandlerFactory::getStatisticsManager()
{
    return m_statisticsManager;
}

RoomManager& RequestHandlerFactory::getRoomManager()
{
    return m_roomManager;
}

GameManager& RequestHandlerFactory::getGameManager()
{
    return m_gameManager;
}

IDataBase* RequestHandlerFactory::getDatabase() const
{
    return m_database;
}
