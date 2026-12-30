#include "Server.h"
#include "ProtocolConstants.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

Server& Server::getInstance()
{
    static Server instance;
    return instance;
}

Server::Server()
    : m_database(&SqliteDatabase::getInstance()),
      m_handlerFactory(m_database),
      m_communicator(m_handlerFactory)
{
    if (!m_database->open())
    {
        throw std::runtime_error("Failed to open trivia database.");
    }
}

Server::~Server()
{
    m_communicator.stop();
    if (m_database != nullptr)
    {
        m_database->close();
    }
}

void Server::run()
{
    std::thread exitThread(&Server::checkForExit, this);
    exitThread.detach();

    m_communicator.bindAndListen();
}

void Server::checkForExit()
{
    std::string command;
    while (std::getline(std::cin, command))
    {
        if (command == Protocol::EXIT_COMMAND)
        {
            std::cout << "Shutdown command received. Stopping server..." << std::endl;
            m_communicator.stop();
            return;
        }
    }
}
