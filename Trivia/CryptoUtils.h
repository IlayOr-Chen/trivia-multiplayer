#pragma once

#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Low-level cryptographic utility helpers for CSPRNG, Base64, and hexadecimal encoding.
 */
namespace CryptoUtils
{
    /**
     * @brief Generates cryptographically secure random bytes using Windows CNG (BCryptGenRandom).
     * @param length Number of random bytes to generate.
     * @return Vector containing @p length secure random bytes.
     * @throws std::runtime_error If OS entropy generation fails.
     */
    std::vector<uint8_t> generateRandomBytes(size_t length);

    /**
     * @brief Encodes raw bytes to a lowercase hexadecimal string (used for DB key persistence).
     * @param data Pointer to raw bytes.
     * @param length Number of bytes.
     * @return Hexadecimal string of length 2 * @p length.
     */
    std::string toHex(const uint8_t* data, size_t length);

    /**
     * @brief Decodes a hexadecimal string back into raw bytes.
     * @param hex Even-length hexadecimal string.
     * @return Decoded byte vector.
     * @throws std::invalid_argument If input length is odd or contains non-hex characters.
     */
    std::vector<uint8_t> fromHex(const std::string& hex);

    /**
     * @brief Encodes raw bytes to a standard RFC 4648 Base64 string.
     * @param data Pointer to raw bytes.
     * @param length Number of bytes.
     * @return Base64-encoded string.
     */
    std::string toBase64(const uint8_t* data, size_t length);

    /**
     * @brief Decodes a standard RFC 4648 Base64 string back into raw bytes.
     * @param encoded Base64 string.
     * @return Decoded byte vector.
     * @throws std::invalid_argument If input contains invalid Base64 syntax.
     */
    std::vector<uint8_t> fromBase64(const std::string& encoded);
}
