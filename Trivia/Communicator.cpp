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

/**
 * @brief Allocates the TCP listening socket and initializes RSA-2048 and OTP crypto engines.
 * @param factory Reference to the shared RequestHandlerFactory managing handlers and managers.
 * @throws std::runtime_error If socket creation or cryptographic initialization fails.
 */
Communicator::Communicator(RequestHandlerFactory& factory)
    : m_handlerFactory(factory)
{
    m_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_serverSocket == INVALID_SOCKET)
    {
        throw std::runtime_error("Communicator::Communicator - socket() failed.");
    }

    // Initialize RSA-2048 server keypair (used to negotiate per-client AES-256 session keys)
    // and load/persist the v5.0.0 OTP master key in SQLite.
    m_rsaCrypto = std::make_unique<RSACryptoAlgorithm>();
    m_otpCrypto = std::make_unique<OTPCryptoAlgorithm>(m_handlerFactory.getDatabase());
    m_cryptoAlgorithm = m_rsaCrypto.get();
}

/**
 * @brief Stops accepting new clients, closes active sockets, and frees all owned handlers/ciphers.
 */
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

/**
 * @brief Signals the accept loop to terminate and closes the listening socket to unblock accept().
 */
void Communicator::stop()
{
    m_isRunning = false;
    if (m_serverSocket != INVALID_SOCKET)
    {
        closesocket(m_serverSocket);
        m_serverSocket = INVALID_SOCKET;
    }
}

/**
 * @brief Binds the listening socket to Protocol::SERVER_PORT and accepts clients until stop().
 * @throws std::runtime_error If bind() or listen() fails.
 */
void Communicator::bindAndListen()
{
    // Enable SO_REUSEADDR so immediate restarts do not fail on sockets lingering in TIME_WAIT.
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

/**
 * @brief Accepts one incoming TCP client, registers its initial LoginRequestHandler, and spawns a worker thread.
 */
void Communicator::startHandleRequests()
{
    SOCKET clientSocket = accept(m_serverSocket, nullptr, nullptr);
    if (clientSocket == INVALID_SOCKET)
    {
        // During graceful shutdown, closing m_serverSocket causes accept() to fail intentionally.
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

/**
 * @brief Processes RSA-2048 -> AES-256-CBC handshake control packets before normal request dispatch.
 *
 * Step 1 (KEY_EXCHANGE_INIT): sends Base64-encoded RSA modulus and exponent to the client.
 * Step 2 (SESSION_KEY): decrypts the client's 32-byte AES key with the server's RSA private key
 * and activates an AESCryptoAlgorithm cipher exclusively for this socket.
 *
 * @param clientSocket Active client socket handle.
 * @param code Incoming binary request opcode.
 * @param payload Raw request payload bytes.
 * @return True if the packet was handled as a handshake packet; false for normal gameplay packets.
 */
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

            // Decrypt the client's 32-byte AES-256 session key using the server's RSA-2048 private key.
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

/**
 * @brief Encrypts the JSON payload inside a framed response packet while preserving its opcode.
 * @param plainFrame Unencrypted framed packet ([1B code][4B length][JSON]).
 * @param cipher Active per-client symmetric cipher (returns plainFrame unchanged if nullptr).
 * @return Re-framed packet ([1B code][4B encryptedLength][IV + ciphertext]).
 */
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

/**
 * @brief Per-client worker thread loop reading framed packets, decrypting, dispatching, and replying.
 * @param clientSocket Accepted TCP client socket handle.
 */
void Communicator::handleNewClient(SOCKET clientSocket)
{
    try
    {
        while (m_isRunning)
        {
            // Step 1: Read fixed 5-byte binary header: [1B opcode][4B big-endian payload length].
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

            // Reject oversized frames before allocating memory to mitigate memory exhaustion DoS.
            if (payloadLength > Protocol::MAX_PACKET_SIZE_BYTES)
            {
                ErrorResponse err;
                err.message = "Payload exceeds maximum allowed packet size.";
                sendAll(clientSocket, JsonResponsePacketSerializer::serializeErrorResponse(err));
                break;
            }

            // Step 2: Read exact payload byte count from the TCP byte stream.
            std::vector<unsigned char> payload(payloadLength);
            if (payloadLength > 0 &&
                !recvExact(clientSocket, reinterpret_cast<char*>(payload.data()), payloadLength))
            {
                break;
            }

            // Step 3: Intercept unencrypted RSA/AES handshake control packets.
            if (handleCryptoHandshake(clientSocket, code, payload))
            {
                continue;
            }

            // Step 4: Look up this client's active state handler and optional AES session cipher.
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

            // Step 5: Decrypt incoming payload if an encrypted session is active.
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

            // Step 6: Validate and execute the request on the client's current state handler.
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

            // Step 7: Apply state transition safely and delete the superseded handler to prevent leaks.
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

            // Step 8: Encrypt outgoing response payload when session encryption is active and transmit.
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

/**
 * @brief Cleans up user login state, active game/room membership, handler memory, cipher, and socket.
 * @param clientSocket Disconnecting client socket handle.
 */
void Communicator::cleanupClient(SOCKET clientSocket)
{
    // Release logical session state first so other players in rooms/games are unblocked immediately.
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

/**
 * @brief Reads an exact byte count from a TCP socket, looping across partial OS recv() returns.
 * @param socket Active client socket handle.
 * @param buffer Destination buffer of at least @p length bytes.
 * @param length Exact number of bytes to read.
 * @return True if all @p length bytes were received; false on clean EOF or socket error.
 */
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

/**
 * @brief Sends an entire byte vector over TCP, looping across partial OS send() returns.
 * @param socket Active client socket handle.
 * @param data Byte buffer to transmit.
 * @return True if every byte was transmitted; false on socket error.
 */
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
