#include "Communicator.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

Communicator::Communicator(RequestHandlerFactory& factory)
    : m_handlerFactory(factory)
{
    m_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_serverSocket == INVALID_SOCKET)
    {
        throw std::runtime_error("Communicator::Communicator - socket() failed.");
    }
}

Communicator::~Communicator()
{
    stop();

    std::lock_guard<std::mutex> lock(m_clientsMutex);
    for (auto& entry : m_clients)
    {
        closesocket(entry.first);
        delete entry.second;
    }
    m_clients.clear();
}

void Communicator::stop()
{
    m_isRunning = false;
    if (m_serverSocket != INVALID_SOCKET)
    {
        closesocket(m_serverSocket);
        m_serverSocket = INVALID_SOCKET;
    }
}

void Communicator::bindAndListen()
{
    // Allow rapid server restarts without waiting for TIME_WAIT expiration.
    const int optVal = 1;
    setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&optVal), sizeof(optVal));

    sockaddr_in sa = {};
    sa.sin_port = htons(Protocol::SERVER_PORT);
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_serverSocket, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) == SOCKET_ERROR)
    {
        throw std::runtime_error("Communicator::bindAndListen - bind() failed.");
    }

    if (listen(m_serverSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        throw std::runtime_error("Communicator::bindAndListen - listen() failed.");
    }

    m_isRunning = true;
    std::cout << "Trivia server listening on port " << Protocol::SERVER_PORT << std::endl;

    while (m_isRunning)
    {
        startHandleRequests();
    }
}

void Communicator::startHandleRequests()
{
    SOCKET clientSocket = accept(m_serverSocket, nullptr, nullptr);
    if (clientSocket == INVALID_SOCKET)
    {
        if (!m_isRunning)
        {
            return;
        }
        std::cerr << "accept() failed with WSA error: " << WSAGetLastError() << std::endl;
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_clientsMutex);
        m_clients[clientSocket] = m_handlerFactory.createLoginRequestHandler();
    }

    std::cout << "Client connected (socket=" << clientSocket << ")." << std::endl;
    std::thread clientThread(&Communicator::handleNewClient, this, clientSocket);
    clientThread.detach();
}

void Communicator::handleNewClient(SOCKET clientSocket)
{
    try
    {
        while (m_isRunning)
        {
            // Read fixed 5-byte binary header: [1-byte opcode][4-byte big-endian payload length].
            unsigned char header[Protocol::HEADER_SIZE_BYTES] = {};
            if (!recvExact(clientSocket, reinterpret_cast<char*>(header), Protocol::HEADER_SIZE_BYTES))
            {
                break;
            }

            const uint8_t code = header[0];
            const uint32_t payloadLength =
                (static_cast<uint32_t>(header[1]) << 24) |
                (static_cast<uint32_t>(header[2]) << 16) |
                (static_cast<uint32_t>(header[3]) << 8) |
                static_cast<uint32_t>(header[4]);

            if (payloadLength > Protocol::MAX_PACKET_SIZE_BYTES)
            {
                ErrorResponse err;
                err.message = "Payload exceeds maximum allowed packet size.";
                sendAll(clientSocket, JsonResponsePacketSerializer::serializeErrorResponse(err));
                break;
            }

            std::vector<unsigned char> payload(payloadLength);
            if (payloadLength > 0 &&
                !recvExact(clientSocket, reinterpret_cast<char*>(payload.data()), payloadLength))
            {
                break;
            }

            RequestInfo reqInfo;
            reqInfo.id = static_cast<RequestId>(code);
            reqInfo.receivalTime = std::time(nullptr);
            reqInfo.buffer = std::move(payload);

            IRequestHandler* currentHandler = nullptr;
            {
                std::lock_guard<std::mutex> lock(m_clientsMutex);
                auto it = m_clients.find(clientSocket);
                if (it == m_clients.end())
                {
                    break;
                }
                currentHandler = it->second;
            }

            RequestResult reqResult;
            try
            {
                if (currentHandler->isRequestRelevant(reqInfo))
                {
                    reqResult = currentHandler->handleRequest(reqInfo, clientSocket);
                }
                else
                {
                    ErrorResponse err;
                    err.message = "Request is not valid in the current client state.";
                    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(err);
                    reqResult.newHandler = currentHandler;
                }
            }
            catch (const std::exception& parseErr)
            {
                ErrorResponse err;
                err.message = std::string("Malformed request: ") + parseErr.what();
                reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(err);
                reqResult.newHandler = currentHandler;
            }

            // Transition state safely and release the replaced handler to prevent memory leaks.
            if (reqResult.newHandler != nullptr && reqResult.newHandler != currentHandler)
            {
                std::lock_guard<std::mutex> lock(m_clientsMutex);
                auto it = m_clients.find(clientSocket);
                if (it != m_clients.end())
                {
                    delete it->second;
                    it->second = reqResult.newHandler;
                }
                else
                {
                    delete reqResult.newHandler;
                    break;
                }
            }

            if (!sendAll(clientSocket, reqResult.response))
            {
                break;
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Client handler exception (socket=" << clientSocket << "): " << e.what() << std::endl;
    }

    cleanupClient(clientSocket);
}

void Communicator::cleanupClient(SOCKET clientSocket)
{
    // Log out user and remove from any active games/rooms if they disconnected unexpectedly.
    const std::string username = m_handlerFactory.getLoginManager().logoutBySocket(clientSocket);
    if (!username.empty())
    {
        m_handlerFactory.getGameManager().removePlayerFromAllGames(username);
        m_handlerFactory.getRoomManager().removeUserFromAllRooms(username);
    }

    {
        std::lock_guard<std::mutex> lock(m_clientsMutex);
        auto it = m_clients.find(clientSocket);
        if (it != m_clients.end())
        {
            delete it->second;
            m_clients.erase(it);
        }
    }

    closesocket(clientSocket);
    std::cout << "Client disconnected (socket=" << clientSocket << ")." << std::endl;
}

bool Communicator::recvExact(SOCKET socket, char* buffer, size_t length)
{
    size_t totalReceived = 0;
    while (totalReceived < length)
    {
        const int bytesRead = recv(
            socket,
            buffer + totalReceived,
            static_cast<int>(length - totalReceived),
            0);

        if (bytesRead <= 0)
        {
            return false;
        }

        totalReceived += static_cast<size_t>(bytesRead);
    }
    return true;
}

bool Communicator::sendAll(SOCKET socket, const std::vector<unsigned char>& data)
{
    size_t totalSent = 0;
    while (totalSent < data.size())
    {
        const int bytesSent = send(
            socket,
            reinterpret_cast<const char*>(data.data() + totalSent),
            static_cast<int>(data.size() - totalSent),
            0);

        if (bytesSent <= 0)
        {
            return false;
        }

        totalSent += static_cast<size_t>(bytesSent);
    }
    return true;
}
