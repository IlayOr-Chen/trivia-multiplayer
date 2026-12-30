#pragma once

#include <string>

/**
 * @brief Pure virtual interface for symmetric and asymmetric cryptographic algorithms (v5.0.0/v5.0.1).
 *
 * Every concrete implementation guarantees the round-trip invariant:
 * decrypt(encrypt(m)) == m for any valid message m.
 */
class ICryptoAlgorithm
{
public:
    virtual ~ICryptoAlgorithm() = default;

    /**
     * @brief Encrypts a plaintext byte string into ciphertext.
     * @param message Raw plaintext bytes.
     * @return Encrypted ciphertext bytes.
     */
    virtual std::string encrypt(const std::string& message) = 0;

    /**
     * @brief Decrypts a ciphertext byte string back into its original plaintext.
     * @param cipher Encrypted ciphertext bytes produced by encrypt().
     * @return Original plaintext bytes.
     */
    virtual std::string decrypt(const std::string& cipher) = 0;

    /**
     * @brief Returns a human-readable identifier of the algorithm (e.g., "AES-256-CBC").
     * @return Algorithm name string.
     */
    virtual std::string getAlgorithmName() const = 0;
};

/// Alias matching the base class name referenced in the v5.0.0 specification.
using CryptoAlgorithm = ICryptoAlgorithm;
