#pragma once

#include <WinSock2.h>
#include <Windows.h>
#include <atomic>
#include <map>
#include <mutex>
#include <vector>
#include "IRequestHandler.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Multithreaded TCP server socket manager handling client connections and binary framing.
 *
 * Accepts incoming TCP connections, spawns a dedicated worker thread per client,
 * parses framed binary packets, dispatches them to each client's active IRequestHandler,
 * and ensures leak-free handler lifecycle and disconnect cleanup.
 */
class Communicator
{
public:
    /**
     * @brief Creates the listening TCP socket and binds this communicator to the handler factory.
     * @param factory Reference to the shared RequestHandlerFactory.
     * @throws std::runtime_error If socket creation fails.
     */
    explicit Communicator(RequestHandlerFactory& factory);

    /**
     * @brief Closes all client and listening sockets and frees all owned request handlers.
     */
    ~Communicator();

    Communicator(const Communicator&) = delete;
    Communicator& operator=(const Communicator&) = delete;

    /**
     * @brief Binds to Protocol::SERVER_PORT and enters the blocking client accept loop.
     * @throws std::runtime_error If bind() or listen() fails.
     */
    void bindAndListen();

    /**
     * @brief Signals the accept loop to stop and closes the listening socket.
     */
    void stop();

private:
    /**
     * @brief Accepts a single incoming client connection and detaches its worker thread.
     */
    void startHandleRequests();

    /**
     * @brief Worker thread loop serving a single connected TCP client until disconnect.
     * @param clientSocket Accepted TCP client socket handle.
     */
    void handleNewClient(SOCKET clientSocket);

    /**
     * @brief Cleans up user sessions, rooms, handler memory, and socket for a disconnected client.
     * @param clientSocket Disconnecting client socket handle.
     */
    void cleanupClient(SOCKET clientSocket);

    /**
     * @brief Reads exactly @p length bytes from a TCP stream socket.
     * @param socket Active client socket.
     * @param buffer Destination buffer of at least @p length bytes.
     * @param length Exact byte count required.
     * @return True if all bytes were read; false on clean EOF or socket error.
     */
    static bool recvExact(SOCKET socket, char* buffer, size_t length);

    /**
     * @brief Writes all bytes of @p data to a TCP stream socket, handling partial sends.
     * @param socket Active client socket.
     * @param data Byte buffer to transmit.
     * @return True if all bytes were transmitted; false on socket error.
     */
    static bool sendAll(SOCKET socket, const std::vector<unsigned char>& data);

    SOCKET m_serverSocket = INVALID_SOCKET;
    std::atomic<bool> m_isRunning{ false };
    std::map<SOCKET, IRequestHandler*> m_clients;
    std::mutex m_clientsMutex;
    RequestHandlerFactory& m_handlerFactory;
};
