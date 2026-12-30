#include "Communicator.h"
#include "AESCryptoAlgorithm.h"
#include "CryptoUtils.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "json.hpp"
#include <ctime>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

using json = nlohmann::json;

Communicator::Communicator(RequestHandlerFactory& factory)
    : m_handlerFactory(factory)
{
    m_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_serverSocket == INVALID_SOCKET)
    {
        throw std::runtime_error("Communicator::Communicator - socket() failed.");
    }

    // Initialize RSA-2048 server keypair (used to securely negotiate per-client AES-256 keys)
    // and OTP key persisted in SQLite (v5.0.0).
    m_rsaCrypto = std::make_unique<RSACryptoAlgorithm>();
    m_otpCrypto = std::make_unique<OTPCryptoAlgorithm>(m_handlerFactory.getDatabase());
    m_cryptoAlgorithm = m_rsaCrypto.get();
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
    m_clientCiphers.clear();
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
    std::cout << "Trivia server listening on port " << Protocol::SERVER_PORT
              << " (Crypto: " << m_cryptoAlgorithm->getAlgorithmName() << " + AES-256-CBC)" << std::endl;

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

bool Communicator::handleCryptoHandshake(
    SOCKET clientSocket,
    uint8_t code,
    const std::vector<unsigned char>& payload)
{
    const RequestId reqId = static_cast<RequestId>(code);

    if (reqId == RequestId::KEY_EXCHANGE_INIT)
    {
        std::string modulusB64;
        std::string exponentB64;
        m_rsaCrypto->exportPublicKeyBase64(modulusB64, exponentB64);

        json j = {
            { "algorithm", m_rsaCrypto->getAlgorithmName() },
            { "modulus", modulusB64 },
            { "exponent", exponentB64 }
        };

        sendAll(clientSocket, JsonResponsePacketSerializer::buildPacket(KEY_EXCHANGE_RESPONSE, j.dump()));
        return true;
    }

    if (reqId == RequestId::SESSION_KEY)
    {
        try
        {
            const std::string payloadStr(payload.begin(), payload.end());
            const json j = json::parse(payloadStr);
            const std::string encryptedKeyB64 = j.at("encryptedKey").get<std::string>();
            const std::vector<uint8_t> encryptedKeyBytes = CryptoUtils::fromBase64(encryptedKeyB64);

            // Decrypt the client's 32-byte AES-256 session key using our RSA-2048 private key.
            const std::string encryptedKeyStr(
                reinterpret_cast<const char*>(encryptedKeyBytes.data()),
                encryptedKeyBytes.size());
            const std::string decryptedKeyStr = m_rsaCrypto->decrypt(encryptedKeyStr);

            const std::vector<uint8_t> aesKey(decryptedKeyStr.begin(), decryptedKeyStr.end());
            auto sessionCipher = std::make_unique<AESCryptoAlgorithm>(aesKey);

            {
                std::lock_guard<std::mutex> lock(m_clientsMutex);
                m_clientCiphers[clientSocket] = std::move(sessionCipher);
            }

            json ack = {
                { "status", Protocol::STATUS_OK },
                { "cipher", "AES-256-CBC" }
            };
            sendAll(clientSocket, JsonResponsePacketSerializer::buildPacket(SESSION_KEY_ACK, ack.dump()));
            std::cout << "Encrypted AES-256-CBC session established (socket=" << clientSocket << ")." << std::endl;
        }
        catch (const std::exception& e)
        {
            ErrorResponse err;
            err.message = std::string("Key exchange failed: ") + e.what();
            sendAll(clientSocket, JsonResponsePacketSerializer::serializeErrorResponse(err));
        }
        return true;
    }

    return false;
}

std::vector<unsigned char> Communicator::encryptResponseFrame(
    const std::vector<unsigned char>& plainFrame,
    ICryptoAlgorithm* cipher)
{
    if (cipher == nullptr || plainFrame.size() < Protocol::HEADER_SIZE_BYTES)
    {
        return plainFrame;
    }

    const uint8_t code = plainFrame[0];
    const std::string plainPayload(
        plainFrame.begin() + static_cast<std::ptrdiff_t>(Protocol::HEADER_SIZE_BYTES),
        plainFrame.end());

    const std::string encryptedPayload = cipher->encrypt(plainPayload);
    return JsonResponsePacketSerializer::buildPacket(code, encryptedPayload);
}

void Communicator::handleNewClient(SOCKET clientSocket)
{
    try
    {
        while (m_isRunning)
        {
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

            // Process unencrypted RSA/AES session handshake packets first.
            if (handleCryptoHandshake(clientSocket, code, payload))
            {
                continue;
            }

            IRequestHandler* currentHandler = nullptr;
            ICryptoAlgorithm* activeCipher = nullptr;
            {
                std::lock_guard<std::mutex> lock(m_clientsMutex);
                auto it = m_clients.find(clientSocket);
                if (it == m_clients.end())
                {
                    break;
                }
                currentHandler = it->second;

                auto cipherIt = m_clientCiphers.find(clientSocket);
                if (cipherIt != m_clientCiphers.end())
                {
                    activeCipher = cipherIt->second.get();
                }
            }

            // Decrypt incoming payload if this client has negotiated an encrypted session.
            if (activeCipher != nullptr && !payload.empty())
            {
                try
                {
                    const std::string cipherStr(payload.begin(), payload.end());
                    const std::string plainStr = activeCipher->decrypt(cipherStr);
                    payload.assign(plainStr.begin(), plainStr.end());
                }
                catch (const std::exception& cryptoErr)
                {
                    ErrorResponse err;
                    err.message = std::string("Decryption error: ") + cryptoErr.what();
                    auto resp = encryptResponseFrame(
                        JsonResponsePacketSerializer::serializeErrorResponse(err),
                        activeCipher);
                    sendAll(clientSocket, resp);
                    continue;
                }
            }

            RequestInfo reqInfo;
            reqInfo.id = static_cast<RequestId>(code);
            reqInfo.receivalTime = std::time(nullptr);
            reqInfo.buffer = std::move(payload);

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

            // Encrypt outgoing response payload if session encryption is active.
            const std::vector<unsigned char> wireResponse =
                encryptResponseFrame(reqResult.response, activeCipher);

            if (!sendAll(clientSocket, wireResponse))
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
        m_clientCiphers.erase(clientSocket);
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
