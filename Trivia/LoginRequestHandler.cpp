#include "LoginRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"

LoginRequestHandler::LoginRequestHandler(RequestHandlerFactory& factory, std::map<SOCKET, IRequestHandler*>& clients) : m_handlerFactory(factory), m_clients(clients) {}

bool LoginRequestHandler::isRequestRelevant(RequestInfo req)
{
	return req.id == RequestId::LOGIN || req.id == RequestId::SIGNUP;
}

RequestResult LoginRequestHandler::handleRequest(RequestInfo reqInfo, SOCKET socket)
{
	switch (reqInfo.id)
	{
	case RequestId::LOGIN:
		return login(reqInfo, socket);
		break;
	case RequestId::SIGNUP:
		return signup(reqInfo);
		break;
	default:
		return RequestResult();
	}
}

RequestResult LoginRequestHandler::signup(RequestInfo reqInfo)
{
	RequestResult reqResult;

	SignUpRequest signupReq = JsonRequestPacketDeserializer::deserializeSignupRequest(reqInfo.buffer);
	int code = this->m_handlerFactory.getLoginManager().signup(signupReq.username, signupReq.password, signupReq.email);
	
	if (code == FAIL)
	{
		ErrorResponse res;
		res.message = "SignUp failed";
		reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
		reqResult.newHandler = this;

		return reqResult;
	}
	
	SignupResponse signupRes;
	signupRes.status = SIGNUP_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeSignupResponse(signupRes);
	reqResult.newHandler = this;
	
	return reqResult;
}

RequestResult LoginRequestHandler::login(RequestInfo reqInfo, SOCKET socket)
{
	RequestResult reqResult;

	LoginRequest loginReq = JsonRequestPacketDeserializer::deserializeLoginRequest(reqInfo.buffer);
	int code = this->m_handlerFactory.getLoginManager().login(loginReq.username, loginReq.password, socket);

	if (code == FAIL)
	{
		ErrorResponse res;
		res.message = "Login failed";
		reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
		reqResult.newHandler = this;

		return reqResult;
	}

	LoginResponse loginRes;
	loginRes.status = LOGIN_RESPONSE;

	reqResult.response = JsonResponsePacketSerializer::serializeLoginResponse(loginRes);

	LoggedUser user(loginReq.username, socket);
	reqResult.newHandler = this->m_handlerFactory.createMenuRequestHandler(user, m_clients);

	return reqResult;
}