#pragma once

#include <WinSock2.h>
#include "Requests.h"

struct RequestResult;
struct RequestInfo;

/**
 * @brief Abstract state interface for client connection request handlers.
 *
 * Each connected client transitions through concrete implementations
 * (Login -> Menu -> RoomAdmin/RoomMember -> Game) following the State pattern.
 */
class IRequestHandler
{
public:
    /**
     * @brief Virtual destructor ensuring safe polymorphic deletion through base pointers.
     */
    virtual ~IRequestHandler() = default;

    /**
     * @brief Determines whether this state can handle the incoming request code.
     * @param req Parsed metadata and payload of the incoming client packet.
     * @return True if the request code is valid in this state; otherwise false.
     */
    virtual bool isRequestRelevant(const RequestInfo& req) = 0;

    /**
     * @brief Processes a validated client request and determines the next handler state.
     * @param req Parsed metadata and payload of the incoming client packet.
     * @param socket Active client TCP socket handle.
     * @return Serialized response bytes and the next state handler pointer.
     */
    virtual RequestResult handleRequest(const RequestInfo& req, SOCKET socket) = 0;
};
