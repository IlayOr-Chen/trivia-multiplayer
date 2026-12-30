#pragma comment (lib, "ws2_32.lib")

#include "Server.h"
#include "WSAInitializer.h"
#include <exception>
#include <iostream>

/**
 * @brief Entry point for the Trivia multiplayer server.
 * @return 0 on clean exit; 1 if a fatal exception occurs.
 */
int main()
{
    try
    {
        WSAInitializer wsaInit;
        Server::getInstance().run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal server error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
