#include "WSAInitializer.h"
#include "ProtocolConstants.h"
#include <stdexcept>

/**
 * @brief Initializes the Windows Sockets (Winsock 2.2) runtime via WSAStartup.
 * @throws std::runtime_error If Winsock fails to initialize.
 */
WSAInitializer::WSAInitializer()
{
    WSADATA wsaData = {};
    if (WSAStartup(MAKEWORD(Protocol::WINSOCK_VERSION_MAJOR, Protocol::WINSOCK_VERSION_MINOR), &wsaData) != 0)
    {
        throw std::runtime_error("WSAStartup failed.");
    }
}

/**
 * @brief Releases Windows Sockets resources via WSACleanup.
 *
 * Wraps cleanup in a try/catch block so no exception can ever escape a destructor
 * during stack unwinding.
 */
WSAInitializer::~WSAInitializer()
{
    try
    {
        WSACleanup();
    }
    catch (...)
    {
    }
}
