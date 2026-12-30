#include "Server.h"
#include "ProtocolConstants.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

/**
 * @brief Returns the single process-wide Server instance (thread-safe Meyers Singleton).
 * @return Reference to the unique Server instance.
 */
Server& Server::getInstance()
{
    static Server instance;
    return instance;
}

/**
 * @brief Constructs the Server, wires the database/factory/communicator, and opens SQLite.
 * @throws std::runtime_error If the database file cannot be opened or initialized.
 */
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

/**
 * @brief Stops the TCP communicator and closes the database connection cleanly.
 */
Server::~Server()
{
    m_communicator.stop();
    if (m_database != nullptr)
    {
        m_database->close();
    }
}

/**
 * @brief Launches the background console command watcher and starts the TCP accept loop.
 */
void Server::run()
{
    // Detach the console reader so the main thread can dedicate itself to accepting sockets.
    std::thread exitThread(&Server::checkForExit, this);
    exitThread.detach();

    m_communicator.bindAndListen();
}

/**
 * @brief Reads operator commands from stdin and initiates graceful shutdown on "EXIT".
 */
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
