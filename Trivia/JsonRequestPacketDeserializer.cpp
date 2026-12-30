#include "JsonRequestPacketDeserializer.h"

json JsonRequestPacketDeserializer::parseJson(const std::vector<unsigned char>& buffer)
{
    std::string payload(buffer.begin(), buffer.end());
    return json::parse(payload);
}

LoginRequest JsonRequestPacketDeserializer::deserializeLoginRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    LoginRequest req;
    req.username = j.at("username").get<std::string>();
    req.password = j.at("password").get<std::string>();
    return req;
}

SignUpRequest JsonRequestPacketDeserializer::deserializeSignupRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    SignUpRequest req;
    req.username = j.at("username").get<std::string>();
    req.password = j.at("password").get<std::string>();
    req.email = j.at("email").get<std::string>();
    // Optional v1.0.4 bonus profile fields default to empty string when omitted.
    req.address = j.value("address", "");
    req.phone = j.value("phone", "");
    req.birthDate = j.value("birthDate", "");
    return req;
}

GetPlayersInRoomRequest JsonRequestPacketDeserializer::deserializeGetPlayersRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    GetPlayersInRoomRequest req;
    req.roomId = j.at("roomId").get<unsigned int>();
    return req;
}

JoinRoomRequest JsonRequestPacketDeserializer::deserializeJoinRoomRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    JoinRoomRequest req;
    req.roomId = j.at("roomId").get<unsigned int>();
    return req;
}

CreateRoomRequest JsonRequestPacketDeserializer::deserializeCreateRoomRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    CreateRoomRequest req;
    req.roomName = j.at("roomName").get<std::string>();
    req.maxUsers = j.at("maxUsers").get<unsigned int>();
    req.questionCount = j.at("questionCount").get<unsigned int>();
    req.answerTimeout = j.at("answerTimeout").get<unsigned int>();
    return req;
}

SubmitAnswerRequest JsonRequestPacketDeserializer::deserializeSubmitAnswerRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    SubmitAnswerRequest req;
    req.answerId = j.at("answerId").get<unsigned int>();
    return req;
}

AddQuestionRequest JsonRequestPacketDeserializer::deserializeAddQuestionRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    AddQuestionRequest req;
    req.question = j.at("question").get<std::string>();
    req.correctAnswer = j.at("correctAnswer").get<std::string>();
    req.wrongAnswer1 = j.at("wrongAnswer1").get<std::string>();
    req.wrongAnswer2 = j.at("wrongAnswer2").get<std::string>();
    req.wrongAnswer3 = j.at("wrongAnswer3").get<std::string>();
    return req;
}
