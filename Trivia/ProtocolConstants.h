#pragma once

#include <cstddef>
#include <cstdint>

/**
 * @brief Centralized protocol, server, gameplay, and database constants.
 *
 * Eliminates magic numbers across the server codebase and guarantees consistent
 * framing and validation boundaries across all modules.
 */
namespace Protocol
{
    // Network & TCP framing constants
    constexpr uint16_t SERVER_PORT = 5732;
    constexpr size_t CODE_SIZE_BYTES = 1;
    constexpr size_t LENGTH_SIZE_BYTES = 4;
    constexpr size_t HEADER_SIZE_BYTES = CODE_SIZE_BYTES + LENGTH_SIZE_BYTES;
    constexpr uint32_t MAX_PACKET_SIZE_BYTES = 1048576; // 1 MiB safety limit
    constexpr int BITS_PER_BYTE = 8;
    constexpr int BYTE_MASK = 0xFF;

    // Operation status codes
    constexpr unsigned int STATUS_OK = 1;
    constexpr unsigned int STATUS_FAIL = 0;
    constexpr int DB_ERROR = -1;

    // Room & gameplay constants
    constexpr unsigned int INVALID_ROOM_ID = 0;
    constexpr unsigned int FIRST_ROOM_ID = 1;
    constexpr unsigned int MIN_ROOM_PLAYERS = 1;
    constexpr unsigned int MAX_ROOM_PLAYERS = 50;
    constexpr unsigned int MIN_QUESTIONS_PER_GAME = 1;
    constexpr unsigned int MAX_QUESTIONS_PER_GAME = 50;
    constexpr unsigned int MIN_ANSWER_TIMEOUT_SEC = 5;
    constexpr unsigned int MAX_ANSWER_TIMEOUT_SEC = 120;

    // Head-to-Head (1v1) matchmaking defaults
    constexpr unsigned int HEAD_TO_HEAD_MAX_PLAYERS = 2;
    constexpr unsigned int HEAD_TO_HEAD_QUESTION_COUNT = 5;
    constexpr unsigned int HEAD_TO_HEAD_TIMEOUT_SEC = 15;

    // Question & scoring constants
    constexpr size_t CORRECT_ANSWER_INDEX = 0;
    constexpr size_t ANSWERS_PER_QUESTION = 4;
    constexpr unsigned int TIMEOUT_ANSWER_ID = 0;
    constexpr int POINTS_PER_CORRECT_ANSWER = 100;
    constexpr float TIME_PENALTY_FACTOR = 5.0f;
    constexpr int TOP_HIGH_SCORES_LIMIT = 5;

    // Database & server control constants
    constexpr const char* DEFAULT_DB_NAME = "Trivia.db";
    constexpr const char* EXIT_COMMAND = "EXIT";
    constexpr int WINSOCK_VERSION_MAJOR = 2;
    constexpr int WINSOCK_VERSION_MINOR = 2;
}
