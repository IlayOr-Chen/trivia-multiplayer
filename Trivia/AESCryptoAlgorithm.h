#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "ICryptoAlgorithm.h"

/**
 * @brief AES-256-CBC symmetric cipher backed by Windows Cryptography API: Next Generation (CNG).
 *
 * Wire format of encrypt(): [16-byte random IV][PKCS#7-padded AES-256-CBC ciphertext].
 * Interoperates directly with .NET System.Security.Cryptography.Aes (CBC + PKCS7).
 */
class AESCryptoAlgorithm : public ICryptoAlgorithm
{
public:
    static constexpr size_t AES_KEY_SIZE_BYTES = 32;   // 256-bit key
    static constexpr size_t AES_BLOCK_SIZE_BYTES = 16; // 128-bit block / IV

    /**
     * @brief Constructs an AES-256-CBC cipher with a fresh randomly generated 256-bit key.
     */
    AESCryptoAlgorithm();

    /**
     * @brief Constructs an AES-256-CBC cipher initialized with an explicit 32-byte key.
     * @param key Raw 32-byte AES-256 key.
     * @throws std::invalid_argument If @p key.size() != 32.
     */
    explicit AESCryptoAlgorithm(const std::vector<uint8_t>& key);

    ~AESCryptoAlgorithm() override;

    AESCryptoAlgorithm(const AESCryptoAlgorithm&) = delete;
    AESCryptoAlgorithm& operator=(const AESCryptoAlgorithm&) = delete;

    std::string encrypt(const std::string& message) override;
    std::string decrypt(const std::string& cipher) override;
    std::string getAlgorithmName() const override { return "AES-256-CBC"; }

private:
    void initializeKey(const std::vector<uint8_t>& key);

    BCRYPT_ALG_HANDLE m_algHandle = nullptr;
    BCRYPT_KEY_HANDLE m_keyHandle = nullptr;
    std::vector<uint8_t> m_keyObject;
    std::mutex m_mutex;
};
