#pragma once

#include "Communicator.h"
#include "IDatabase.h"
#include "RequestHandlerFactory.h"

/**
 * Top-level Trivia server orchestrator implemented as a thread-safe Meyers Singleton.
 *
 * Coordinates database initialization, the console EXIT watcher thread,
 * and the multithreaded TCP Communicator accept loop.
 */
class Server
{
public:
    /**
     * Returns the single process-wide Server instance (v1.0.4 Singleton bonus).
     *
     * @return Reference to the singleton Server instance.
     */
    static Server& getInstance();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    /**
     * Starts the console command listener thread and begins accepting TCP clients.
     */
    void run();

private:
    Server();
    ~Server();

    /**
     * Background console loop waiting for the "EXIT" command to shut down cleanly.
     */
    void checkForExit();

    IDataBase* m_database;
    RequestHandlerFactory m_handlerFactory;
    Communicator m_communicator;
};
