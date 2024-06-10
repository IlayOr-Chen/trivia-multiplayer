#include "Server.h"
#include <string>
#include <thread>
#include <iostream>

Server::Server() : m_database(new SqliteDatabase()), m_handlerFactory(m_database), m_communicator(m_handlerFactory) 
{
	this->m_database->open();
}

Server::~Server() {}

void Server::run()
{
	std::thread t(&Server::checkForExit, this);
	t.detach();
	
	m_communicator.bindAndListen();
	
}

void Server::checkForExit()
{
	std::string message = "";

	while (message != "EXIT")
	{
		std::getline(std::cin, message);
	}
	exit(0);
}
