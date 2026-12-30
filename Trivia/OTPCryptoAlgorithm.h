#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>
#include "ICryptoAlgorithm.h"
#include "IDatabase.h"

/**
 * @brief One-Time Pad (OTP) XOR cipher with database key persistence (v5.0.0 bonus).
 *
 * Encrypts and decrypts messages by XORing each byte with a cryptographically random
 * key byte of at least the same length. The key is persisted in SQLite (CRYPTO_KEYS)
 * and automatically extended with CSPRNG bytes if a longer message arrives.
 */
class OTPCryptoAlgorithm : public ICryptoAlgorithm
{
public:
    static constexpr size_t DEFAULT_OTP_KEY_BYTES = 1024;
    static constexpr const char* DEFAULT_DB_KEY_NAME = "OTP_MASTER_KEY";

    /**
     * @brief Loads an existing OTP key from @p database or generates and stores a new one.
     * @param database Non-owning pointer to IDataBase for key persistence (optional; may be nullptr).
     * @param keyName Database key identifier in CRYPTO_KEYS.
     * @param initialKeyLength Initial pad length in bytes if generating a new key.
     */
    explicit OTPCryptoAlgorithm(
        IDataBase* database = nullptr,
        std::string keyName = DEFAULT_DB_KEY_NAME,
        size_t initialKeyLength = DEFAULT_OTP_KEY_BYTES);

    /**
     * @brief Constructs an OTPCryptoAlgorithm initialized with an explicit raw key buffer.
     * @param key Explicit pad bytes.
     */
    explicit OTPCryptoAlgorithm(std::vector<uint8_t> key);

    std::string encrypt(const std::string& message) override;
    std::string decrypt(const std::string& cipher) override;
    std::string getAlgorithmName() const override { return "OTP-XOR"; }

    /**
     * @brief Returns the current OTP key bytes (primarily for diagnostics and testing).
     * @return Copy of the internal key byte vector.
     */
    std::vector<uint8_t> getKey() const;

private:
    /**
     * @brief Ensures m_key has at least @p requiredLength bytes, extending and persisting if needed.
     * @param requiredLength Minimum pad size required for the current operation.
     */
    void ensureKeyCapacityLocked(size_t requiredLength);

    /**
     * @brief Applies bitwise XOR between @p input and the prefix of m_key.
     * @param input Input plaintext or ciphertext bytes.
     * @return Transformed byte string.
     */
    std::string xorWithKeyLocked(const std::string& input);

    IDataBase* m_database = nullptr;
    std::string m_keyName;
    std::vector<uint8_t> m_key;
    mutable std::mutex m_mutex;
};
