#include "JsonRequestPacketDeserializer.h"

/**
 * @brief Converts a raw UTF-8 byte buffer into a parsed nlohmann::json object.
 * @param buffer Raw UTF-8 JSON bytes extracted from the incoming binary packet.
 * @return Parsed JSON document.
 * @throws nlohmann::json::parse_error If the payload is not valid JSON.
 */
json JsonRequestPacketDeserializer::parseJson(const std::vector<unsigned char>& buffer)
{
    std::string payload(buffer.begin(), buffer.end());
    return json::parse(payload);
}

/**
 * @brief Deserializes a LOGIN request JSON buffer into a LoginRequest struct.
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated LoginRequest containing username and password.
 */
LoginRequest JsonRequestPacketDeserializer::deserializeLoginRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    LoginRequest req;
    req.username = j.at("username").get<std::string>();
    req.password = j.at("password").get<std::string>();
    return req;
}

/**
 * @brief Deserializes a SIGNUP request JSON buffer (with optional v1.0.4 extended profile fields).
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated SignUpRequest struct.
 */
SignUpRequest JsonRequestPacketDeserializer::deserializeSignupRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    SignUpRequest req;
    req.username = j.at("username").get<std::string>();
    req.password = j.at("password").get<std::string>();
    req.email = j.at("email").get<std::string>();
    // Optional v1.0.4 bonus profile fields default cleanly to empty strings when omitted.
    req.address = j.value("address", "");
    req.phone = j.value("phone", "");
    req.birthDate = j.value("birthDate", "");
    return req;
}

/**
 * @brief Deserializes a GET_PLAYERS_IN_ROOM request JSON buffer.
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated GetPlayersInRoomRequest containing roomId.
 */
GetPlayersInRoomRequest JsonRequestPacketDeserializer::deserializeGetPlayersRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    GetPlayersInRoomRequest req;
    req.roomId = j.at("roomId").get<unsigned int>();
    return req;
}

/**
 * @brief Deserializes a JOIN_ROOM request JSON buffer.
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated JoinRoomRequest containing roomId.
 */
JoinRoomRequest JsonRequestPacketDeserializer::deserializeJoinRoomRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    JoinRoomRequest req;
    req.roomId = j.at("roomId").get<unsigned int>();
    return req;
}

/**
 * @brief Deserializes a CREATE_ROOM request JSON buffer.
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated CreateRoomRequest containing roomName, maxUsers, questionCount, and answerTimeout.
 */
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

/**
 * @brief Deserializes a SUBMIT_ANSWER request JSON buffer (v4.0.0).
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated SubmitAnswerRequest containing selected answerId (1..4 or 0 for timeout).
 */
SubmitAnswerRequest JsonRequestPacketDeserializer::deserializeSubmitAnswerRequest(const std::vector<unsigned char>& buffer)
{
    const json j = parseJson(buffer);

    SubmitAnswerRequest req;
    req.answerId = j.at("answerId").get<unsigned int>();
    return req;
}

/**
 * @brief Deserializes an ADD_QUESTION request JSON buffer (v4.0.1 bonus).
 * @param buffer Raw UTF-8 JSON payload bytes.
 * @return Populated AddQuestionRequest containing the question prompt and 4 answer choices.
 */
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
