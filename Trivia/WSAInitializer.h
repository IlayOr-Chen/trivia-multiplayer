#pragma once

#include <WinSock2.h>
#include <Windows.h>

/**
 * @brief RAII guard that initializes and cleans up the Windows Sockets (Winsock2) library.
 */
class WSAInitializer
{
public:
    /**
     * @brief Calls WSAStartup for Winsock 2.2.
     * @throws std::runtime_error If Winsock initialization fails.
     */
    WSAInitializer();

    /**
     * @brief Calls WSACleanup safely without allowing exceptions to escape.
     */
    ~WSAInitializer();

    WSAInitializer(const WSAInitializer&) = delete;
    WSAInitializer& operator=(const WSAInitializer&) = delete;
};
