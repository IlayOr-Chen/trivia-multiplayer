#include "LoginRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs a LoginRequestHandler bound to the shared handler factory.
 * @param factory Reference to the RequestHandlerFactory.
 */
LoginRequestHandler::LoginRequestHandler(RequestHandlerFactory& factory)
    : m_handlerFactory(factory)
{
}

/**
 * @brief Checks whether the incoming request is LOGIN or SIGNUP.
 * @param req Incoming parsed request envelope.
 * @return True if req.id is LOGIN or SIGNUP; otherwise false.
 */
bool LoginRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LOGIN || req.id == RequestId::SIGNUP;
}

/**
 * @brief Dispatches LOGIN or SIGNUP requests to their dedicated handler methods.
 * @param reqInfo Incoming request envelope.
 * @param socket Active client TCP socket handle.
 * @return RequestResult containing the serialized response and next state handler.
 */
RequestResult LoginRequestHandler::handleRequest(const RequestInfo& reqInfo, SOCKET socket)
{
    switch (reqInfo.id)
    {
    case RequestId::LOGIN:
        return login(reqInfo, socket);
    case RequestId::SIGNUP:
        return signup(reqInfo);
    default:
    {
        ErrorResponse err;
        err.message = "Request is not relevant to LoginRequestHandler.";
        RequestResult result;
        result.response = JsonResponsePacketSerializer::serializeErrorResponse(err);
        result.newHandler = this;
        return result;
    }
    }
}

/**
 * @brief Deserializes a SIGNUP payload, validates/registers the user, and stays in Login state.
 * @param reqInfo Incoming SIGNUP request envelope.
 * @return SignupResponse on success or ErrorResponse with validation reason on failure.
 */
RequestResult LoginRequestHandler::signup(const RequestInfo& reqInfo)
{
    RequestResult reqResult;
    const SignUpRequest signupReq = JsonRequestPacketDeserializer::deserializeSignupRequest(reqInfo.buffer);

    std::string errorMsg;
    const int code = m_handlerFactory.getLoginManager().signup(
        signupReq.username,
        signupReq.password,
        signupReq.email,
        signupReq.address,
        signupReq.phone,
        signupReq.birthDate,
        errorMsg);

    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        ErrorResponse err;
        err.message = errorMsg.empty() ? "SignUp failed." : errorMsg;
        reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(err);
        reqResult.newHandler = this;
        return reqResult;
    }

    SignupResponse signupRes;
    signupRes.status = Protocol::STATUS_OK;
    reqResult.response = JsonResponsePacketSerializer::serializeSignupResponse(signupRes);
    // Remain in LoginRequestHandler so the client explicitly logs in after registering.
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Deserializes a LOGIN payload, authenticates the user, and transitions to MenuRequestHandler.
 * @param reqInfo Incoming LOGIN request envelope.
 * @param socket Active client TCP socket handle associated with the new session.
 * @return LoginResponse + MenuRequestHandler on success, or ErrorResponse + this on failure.
 */
RequestResult LoginRequestHandler::login(const RequestInfo& reqInfo, SOCKET socket)
{
    RequestResult reqResult;
    const LoginRequest loginReq = JsonRequestPacketDeserializer::deserializeLoginRequest(reqInfo.buffer);

    std::string errorMsg;
    const int code = m_handlerFactory.getLoginManager().login(
        loginReq.username,
        loginReq.password,
        socket,
        errorMsg);

    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        ErrorResponse err;
        err.message = errorMsg.empty() ? "Login failed." : errorMsg;
        reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(err);
        reqResult.newHandler = this;
        return reqResult;
    }

    LoginResponse loginRes;
    loginRes.status = Protocol::STATUS_OK;
    reqResult.response = JsonResponsePacketSerializer::serializeLoginResponse(loginRes);

    LoggedUser user(loginReq.username, socket);
    reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(user);
    return reqResult;
}
