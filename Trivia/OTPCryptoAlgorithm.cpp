#include "OTPCryptoAlgorithm.h"
#include "CryptoUtils.h"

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

    if (m_key.empty())
    {
        m_key = CryptoUtils::generateRandomBytes(initialKeyLength);
        if (m_database != nullptr)
        {
            m_database->saveCryptoKey(m_keyName, CryptoUtils::toHex(m_key.data(), m_key.size()));
        }
    }
}

OTPCryptoAlgorithm::OTPCryptoAlgorithm(std::vector<uint8_t> key)
    : m_key(std::move(key))
{
}

std::string OTPCryptoAlgorithm::encrypt(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    ensureKeyCapacityLocked(message.size());
    return xorWithKeyLocked(message);
}

std::string OTPCryptoAlgorithm::decrypt(const std::string& cipher)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    // XOR is its own inverse: (M ^ K) ^ K == M.
    ensureKeyCapacityLocked(cipher.size());
    return xorWithKeyLocked(cipher);
}

std::vector<uint8_t> OTPCryptoAlgorithm::getKey() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_key;
}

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
