#include "RequestHandlerFactory.h"

RequestHandlerFactory::RequestHandlerFactory(IDataBase* db) : m_database(db), m_loginManager(db), m_roomManager(), m_StatisticsManager(db) {}

MenuRequestHandler* RequestHandlerFactory::createMenuRequestHandler(LoggedUser user, std::map<SOCKET, IRequestHandler*>& clients)
{
	return new MenuRequestHandler(*this, user, clients);
}

LoginRequestHandler* RequestHandlerFactory::createLoginRequestHandler(std::map<SOCKET, IRequestHandler*>& clients)
{
	return new LoginRequestHandler(*this, clients);
}

RoomAdminRequestHandler* RequestHandlerFactory::createRoomAdminRequestHandler(LoggedUser user, Room& room, std::map<SOCKET, IRequestHandler*>& clients)
{
	return new RoomAdminRequestHandler(*this, user, room, this->m_roomManager, clients);
}

RoomMemberRequestHandler* RequestHandlerFactory::createRoomMemberRequestHandler(LoggedUser user, Room& room, std::map<SOCKET, IRequestHandler*>& clients)
{
	return new RoomMemberRequestHandler(*this, user, room, this->m_roomManager, clients);
}

LoginManager& RequestHandlerFactory::getLoginManager()
{
	return this->m_loginManager;
}

StatisticsManager& RequestHandlerFactory::getStatisticsManager()
{
	return this->m_StatisticsManager;
}

RoomManager& RequestHandlerFactory::getRoomManager()
{
	return this->m_roomManager;
}
