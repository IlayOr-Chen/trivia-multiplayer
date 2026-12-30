#include "LoginRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

LoginRequestHandler::LoginRequestHandler(RequestHandlerFactory& factory)
    : m_handlerFactory(factory)
{
}

bool LoginRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LOGIN || req.id == RequestId::SIGNUP;
}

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
    reqResult.newHandler = this;
    return reqResult;
}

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
