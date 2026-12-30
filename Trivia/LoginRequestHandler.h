#pragma once

#include "IRequestHandler.h"

class RequestHandlerFactory;

/**
 * Initial request handler for newly connected unauthenticated clients.
 *
 * Accepts LOGIN and SIGNUP requests and transitions authenticated clients to MenuRequestHandler.
 */
class LoginRequestHandler : public IRequestHandler
{
public:
    /**
     * Constructs a LoginRequestHandler.
     *
     * @param factory Reference to the handler factory.
     */
    explicit LoginRequestHandler(RequestHandlerFactory& factory);

    bool isRequestRelevant(const RequestInfo& req) override;
    RequestResult handleRequest(const RequestInfo& req, SOCKET socket) override;

private:
    /**
     * Deserializes and processes a user registration request.
     *
     * @param reqInfo Incoming request envelope.
     * @return SignupResponse or ErrorResponse while remaining in LoginRequestHandler.
     */
    RequestResult signup(const RequestInfo& reqInfo);

    /**
     * Deserializes and processes a user authentication request.
     *
     * @param reqInfo Incoming request envelope.
     * @param socket Active client socket handle.
     * @return LoginResponse paired with MenuRequestHandler on success, or ErrorResponse on failure.
     */
    RequestResult login(const RequestInfo& reqInfo, SOCKET socket);

    RequestHandlerFactory& m_handlerFactory;
};
