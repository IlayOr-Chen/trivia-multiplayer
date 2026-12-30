#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "json.hpp"
#include "ProtocolConstants.h"
#include "Responses.h"

using json = nlohmann::json;

/**
 * @brief Static utility class that serializes server response structs into binary protocol frames.
 *
 * Wire format: [1-byte ResponseCode][4-byte big-endian uint32 payload length][UTF-8 JSON payload].
 */
class JsonResponsePacketSerializer
{
public:
    /** @brief Serializes a LoginResponse packet. */
    static std::vector<unsigned char> serializeLoginResponse(const LoginResponse& res);

    /** @brief Serializes a SignupResponse packet. */
    static std::vector<unsigned char> serializeSignupResponse(const SignupResponse& res);

    /** @brief Serializes an ErrorResponse packet with a descriptive error message. */
    static std::vector<unsigned char> serializeErrorResponse(const ErrorResponse& res);

    /** @brief Serializes a LogoutResponse packet. */
    static std::vector<unsigned char> serializeLogoutResponse(const LogoutResponse& res);

    /** @brief Serializes a GetRoomsResponse packet containing all joinable rooms. */
    static std::vector<unsigned char> serializeGetRoomsResponse(const GetRoomsResponse& res);

    /** @brief Serializes a GetPlayersInRoomResponse packet. */
    static std::vector<unsigned char> serializeGetPlayersInRoomResponse(const GetPlayersInRoomResponse& res);

    /** @brief Serializes a GetHighScoreResponse packet. */
    static std::vector<unsigned char> serializeGetHighScoreResponse(const GetHighScoreResponse& res);

    /** @brief Serializes a GetPersonalStatsResponse packet. */
    static std::vector<unsigned char> serializeGetPersonalStatsResponse(const GetPersonalStatsResponse& res);

    /** @brief Serializes a JoinRoomResponse packet. */
    static std::vector<unsigned char> serializeJoinRoomResponse(const JoinRoomResponse& res);

    /** @brief Serializes a CreateRoomResponse packet. */
    static std::vector<unsigned char> serializeCreateRoomResponse(const CreateRoomResponse& res);

    /** @brief Serializes a CloseRoomResponse packet. */
    static std::vector<unsigned char> serializeCloseRoomResponse(const CloseRoomResponse& res);

    /** @brief Serializes a StartGameResponse packet. */
    static std::vector<unsigned char> serializeStartGameResponse(const StartGameResponse& res);

    /** @brief Serializes a GetRoomStateResponse packet. */
    static std::vector<unsigned char> serializeGetRoomStateResponse(const GetRoomStateResponse& res);

    /** @brief Serializes a LeaveRoomResponse packet. */
    static std::vector<unsigned char> serializeLeaveRoomResponse(const LeaveRoomResponse& res);

    /** @brief Serializes a LeaveGameResponse packet (v4.0.0). */
    static std::vector<unsigned char> serializeLeaveGameResponse(const LeaveGameResponse& res);

    /** @brief Serializes a GetQuestionResponse packet (v4.0.0). */
    static std::vector<unsigned char> serializeGetQuestionResponse(const GetQuestionResponse& res);

    /** @brief Serializes a SubmitAnswerResponse packet (v4.0.0). */
    static std::vector<unsigned char> serializeSubmitAnswerResponse(const SubmitAnswerResponse& res);

    /** @brief Serializes a GetGameResultsResponse packet (v4.0.0). */
    static std::vector<unsigned char> serializeGetGameResultsResponse(const GetGameResultsResponse& res);

    /** @brief Serializes an AddQuestionResponse packet (v4.0.1 bonus). */
    static std::vector<unsigned char> serializeAddQuestionResponse(const AddQuestionResponse& res);

    /** @brief Serializes a JoinHeadToHeadResponse packet (v4.0.1 bonus). */
    static std::vector<unsigned char> serializeJoinHeadToHeadResponse(const JoinHeadToHeadResponse& res);

    /**
     * @brief Builds a framed binary packet: [1B code][4B big-endian length][payload bytes].
     * @param code Protocol response opcode.
     * @param payload Raw payload string (UTF-8 JSON or encrypted bytes).
     * @return Framed byte vector ready for TCP transmission.
     */
    static std::vector<unsigned char> buildPacket(uint8_t code, const std::string& payload);
};
