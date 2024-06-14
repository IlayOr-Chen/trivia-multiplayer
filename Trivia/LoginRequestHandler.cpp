#include "LoginRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"

LoginRequestHandler::LoginRequestHandler(RequestHandlerFactory& factory) : m_handlerFactory(factory) {}

bool LoginRequestHandler::isRequestRelevant(RequestInfo req)
{
	return req.id == RequestId::LOGIN || req.id == RequestId::SIGNUP;
}

RequestResult LoginRequestHandler::handleRequest(RequestInfo reqInfo)
{
	switch (reqInfo.id)
	{
	case RequestId::LOGIN:
		return login(reqInfo);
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

RequestResult LoginRequestHandler::login(RequestInfo reqInfo)
{
	RequestResult reqResult;

	LoginRequest loginReq = JsonRequestPacketDeserializer::deserializeLoginRequest(reqInfo.buffer);
	int code = this->m_handlerFactory.getLoginManager().login(loginReq.username, loginReq.password);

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

	LoggedUser user(loginReq.username);
	reqResult.newHandler = this->m_handlerFactory.createMenuRequestHandler(user);

	return reqResult;
}