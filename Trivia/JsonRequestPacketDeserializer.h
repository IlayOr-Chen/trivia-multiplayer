#pragma once

#include <string>
#include <vector>
#include "json.hpp"
#include "Requests.h"

using json = nlohmann::json;

/**
 * @brief Static utility class that deserializes incoming UTF-8 JSON request payloads into typed structs.
 */
class JsonRequestPacketDeserializer
{
public:
    /**
     * @brief Deserializes a LOGIN request payload.
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated LoginRequest struct.
     * @throws nlohmann::json::exception On malformed JSON or missing required fields.
     */
    static LoginRequest deserializeLoginRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes a SIGNUP request payload (including optional v1.0.4 extended profile fields).
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated SignUpRequest struct.
     * @throws nlohmann::json::exception On malformed JSON or missing required fields.
     */
    static SignUpRequest deserializeSignupRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes a GET_PLAYERS_IN_ROOM request payload.
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated GetPlayersInRoomRequest struct.
     */
    static GetPlayersInRoomRequest deserializeGetPlayersRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes a JOIN_ROOM request payload.
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated JoinRoomRequest struct.
     */
    static JoinRoomRequest deserializeJoinRoomRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes a CREATE_ROOM request payload.
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated CreateRoomRequest struct.
     */
    static CreateRoomRequest deserializeCreateRoomRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes a SUBMIT_ANSWER request payload (v4.0.0).
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated SubmitAnswerRequest struct.
     */
    static SubmitAnswerRequest deserializeSubmitAnswerRequest(const std::vector<unsigned char>& buffer);

    /**
     * @brief Deserializes an ADD_QUESTION request payload (v4.0.1 bonus).
     * @param buffer Raw UTF-8 JSON payload bytes.
     * @return Populated AddQuestionRequest struct.
     */
    static AddQuestionRequest deserializeAddQuestionRequest(const std::vector<unsigned char>& buffer);

private:
    /**
     * @brief Parses a raw byte buffer as a UTF-8 JSON object.
     * @param buffer Raw UTF-8 payload bytes.
     * @return Parsed nlohmann::json object.
     */
    static json parseJson(const std::vector<unsigned char>& buffer);
};
