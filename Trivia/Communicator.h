#pragma once

#include <WinSock2.h>
#include <Windows.h>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include "ICryptoAlgorithm.h"
#include "IRequestHandler.h"
#include "OTPCryptoAlgorithm.h"
#include "RequestHandlerFactory.h"
#include "RSACryptoAlgorithm.h"

/**
 * @brief Multithreaded TCP server socket manager with hybrid RSA-2048 + AES-256-CBC encryption.
 *
 * Accepts incoming TCP connections, spawns a dedicated worker thread per client,
 * negotiates per-session AES-256-CBC keys using the server's RSA-2048 keypair,
 * transparently decrypts incoming requests and encrypts outgoing responses,
 * and dispatches framed packets to each client's active IRequestHandler.
 */
class Communicator
{
public:
    /**
     * @brief Creates the listening TCP socket and initializes server cryptographic engines.
     * @param factory Reference to the shared RequestHandlerFactory.
     * @throws std::runtime_error If socket or crypto initialization fails.
     */
    explicit Communicator(RequestHandlerFactory& factory);

    /**
     * @brief Closes all sockets and frees all owned request handlers and session ciphers.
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
    void startHandleRequests();
    void handleNewClient(SOCKET clientSocket);
    void cleanupClient(SOCKET clientSocket);

    /**
     * @brief Handles KEY_EXCHANGE_INIT and SESSION_KEY handshake packets for a client socket.
     * @param clientSocket Active client socket.
     * @param code Incoming request opcode.
     * @param payload Raw request payload bytes.
     * @return True if the packet was a handshake control packet and was fully handled.
     */
    bool handleCryptoHandshake(SOCKET clientSocket, uint8_t code, const std::vector<unsigned char>& payload);

    /**
     * @brief Encrypts the payload portion of a serialized response packet using @p cipher.
     * @param plainFrame Plaintext framed packet ([1B code][4B length][JSON]).
     * @param cipher Active per-client symmetric cipher.
     * @return Re-framed packet with encrypted payload ([1B code][4B encLength][ciphertext]).
     */
    static std::vector<unsigned char> encryptResponseFrame(
        const std::vector<unsigned char>& plainFrame,
        ICryptoAlgorithm* cipher);

    static bool recvExact(SOCKET socket, char* buffer, size_t length);
    static bool sendAll(SOCKET socket, const std::vector<unsigned char>& data);

    SOCKET m_serverSocket = INVALID_SOCKET;
    std::atomic<bool> m_isRunning{ false };
    std::map<SOCKET, IRequestHandler*> m_clients;
    std::map<SOCKET, std::unique_ptr<ICryptoAlgorithm>> m_clientCiphers;
    std::mutex m_clientsMutex;
    RequestHandlerFactory& m_handlerFactory;

    // Cryptographic engines (v5.0.0 OTP with DB persistence + v5.0.1 RSA-2048/AES-256)
    std::unique_ptr<RSACryptoAlgorithm> m_rsaCrypto;
    std::unique_ptr<OTPCryptoAlgorithm> m_otpCrypto;
    ICryptoAlgorithm* m_cryptoAlgorithm = nullptr;
};
