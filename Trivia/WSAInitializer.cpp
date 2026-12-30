#include "WSAInitializer.h"
#include "ProtocolConstants.h"
#include <stdexcept>

WSAInitializer::WSAInitializer()
{
    WSADATA wsaData = {};
    if (WSAStartup(MAKEWORD(Protocol::WINSOCK_VERSION_MAJOR, Protocol::WINSOCK_VERSION_MINOR), &wsaData) != 0)
    {
        throw std::runtime_error("WSAStartup failed.");
    }
}

WSAInitializer::~WSAInitializer()
{
    // Destructors must never throw; swallow any cleanup errors safely.
    try
    {
        WSACleanup();
    }
    catch (...)
    {
    }
}
