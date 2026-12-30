#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <mutex>
#include <string>
#include "ICryptoAlgorithm.h"

/**
 * @brief RSA-2048 asymmetric cipher (OAEP-SHA256) backed by Windows CNG (v5.0.1 bonus).
 *
 * Generates a 2048-bit RSA keypair, exports the public key (Modulus + Exponent in Base64)
 * for client-side session-key encryption, and decrypts incoming AES-256 session keys.
 * Interoperates directly with .NET System.Security.Cryptography.RSA (OaepSHA256).
 */
class RSACryptoAlgorithm : public ICryptoAlgorithm
{
public:
    static constexpr ULONG DEFAULT_RSA_KEY_BITS = 2048;

    /**
     * @brief Generates a fresh RSA keypair of @p keyBits strength (default 2048 bits).
     * @param keyBits RSA modulus size in bits.
     * @throws std::runtime_error If CNG key generation fails.
     */
    explicit RSACryptoAlgorithm(ULONG keyBits = DEFAULT_RSA_KEY_BITS);

    ~RSACryptoAlgorithm() override;

    RSACryptoAlgorithm(const RSACryptoAlgorithm&) = delete;
    RSACryptoAlgorithm& operator=(const RSACryptoAlgorithm&) = delete;

    std::string encrypt(const std::string& message) override;
    std::string decrypt(const std::string& cipher) override;
    std::string getAlgorithmName() const override { return "RSA-2048-OAEP-SHA256"; }

    /**
     * @brief Exports the RSA public key components as Base64-encoded big-endian integers.
     * @param outModulusBase64 Output Base64 string for RSA modulus (n).
     * @param outExponentBase64 Output Base64 string for RSA public exponent (e).
     */
    void exportPublicKeyBase64(std::string& outModulusBase64, std::string& outExponentBase64) const;

private:
    BCRYPT_ALG_HANDLE m_algHandle = nullptr;
    BCRYPT_KEY_HANDLE m_keyHandle = nullptr;
    mutable std::mutex m_mutex;
};
