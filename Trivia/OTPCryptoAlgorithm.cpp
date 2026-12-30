#include "OTPCryptoAlgorithm.h"
#include "CryptoUtils.h"

/**
 * @brief Initializes an OTP cipher by loading an existing key from SQLite or generating a new CSPRNG pad.
 * @param database Optional non-owning IDataBase pointer used to persist the key in CRYPTO_KEYS.
 * @param keyName Unique key identifier in the CRYPTO_KEYS table.
 * @param initialKeyLength Number of random pad bytes to generate if no key is stored yet.
 */
OTPCryptoAlgorithm::OTPCryptoAlgorithm(
    IDataBase* database,
    std::string keyName,
    size_t initialKeyLength)
    : m_database(database), m_keyName(std::move(keyName))
{
    if (m_database != nullptr)
    {
        const std::string savedHex = m_database->loadCryptoKey(m_keyName);
        if (!savedHex.empty())
        {
            m_key = CryptoUtils::fromHex(savedHex);
        }
    }

    // Generate and persist a new cryptographically random key on first run.
    if (m_key.empty())
    {
        m_key = CryptoUtils::generateRandomBytes(initialKeyLength);
        if (m_database != nullptr)
        {
            m_database->saveCryptoKey(m_keyName, CryptoUtils::toHex(m_key.data(), m_key.size()));
        }
    }
}

/**
 * @brief Initializes an OTP cipher using an explicit caller-supplied key buffer.
 * @param key Raw key pad bytes.
 */
OTPCryptoAlgorithm::OTPCryptoAlgorithm(std::vector<uint8_t> key)
    : m_key(std::move(key))
{
}

/**
 * @brief Encrypts @p message using bitwise XOR against the random OTP key pad.
 * @param message Raw plaintext byte string.
 * @return Ciphertext string of identical length to @p message.
 */
std::string OTPCryptoAlgorithm::encrypt(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    ensureKeyCapacityLocked(message.size());
    return xorWithKeyLocked(message);
}

/**
 * @brief Decrypts @p cipher back into plaintext using bitwise XOR against the same OTP key pad.
 * @param cipher Ciphertext byte string produced by encrypt().
 * @return Original plaintext byte string.
 */
std::string OTPCryptoAlgorithm::decrypt(const std::string& cipher)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    // Bitwise XOR is its own algebraic inverse: (M ^ K) ^ K == M.
    ensureKeyCapacityLocked(cipher.size());
    return xorWithKeyLocked(cipher);
}

/**
 * @brief Returns a thread-safe copy of the active OTP key pad.
 * @return Vector containing the current OTP key bytes.
 */
std::vector<uint8_t> OTPCryptoAlgorithm::getKey() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_key;
}

/**
 * @brief Extends m_key with additional CSPRNG bytes if an input exceeds the current pad size.
 *
 * Caller must hold m_mutex before invoking this helper. Persists the extended key to SQLite
 * when database backing is configured.
 *
 * @param requiredLength Minimum pad size required in bytes.
 */
void OTPCryptoAlgorithm::ensureKeyCapacityLocked(size_t requiredLength)
{
    if (m_key.size() >= requiredLength)
    {
        return;
    }

    const size_t extraBytes = requiredLength - m_key.size();
    std::vector<uint8_t> extension = CryptoUtils::generateRandomBytes(extraBytes);
    m_key.insert(m_key.end(), extension.begin(), extension.end());

    if (m_database != nullptr && !m_keyName.empty())
    {
        m_database->saveCryptoKey(m_keyName, CryptoUtils::toHex(m_key.data(), m_key.size()));
    }
}

/**
 * @brief Performs byte-by-byte XOR between @p input and the corresponding prefix of m_key.
 *
 * Caller must hold m_mutex and ensure m_key.size() >= input.size() before calling.
 *
 * @param input Plaintext or ciphertext byte string.
 * @return XOR-transformed byte string.
 */
std::string OTPCryptoAlgorithm::xorWithKeyLocked(const std::string& input)
{
    std::string output;
    output.resize(input.size());

    for (size_t i = 0; i < input.size(); ++i)
    {
        const uint8_t byte = static_cast<uint8_t>(input[i]);
        output[i] = static_cast<char>(byte ^ m_key[i]);
    }

    return output;
}
