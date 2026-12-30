#include "AESCryptoAlgorithm.h"
#include "CryptoUtils.h"
#include <cstring>
#include <stdexcept>

#pragma comment(lib, "bcrypt.lib")

AESCryptoAlgorithm::AESCryptoAlgorithm()
{
    initializeKey(CryptoUtils::generateRandomBytes(AES_KEY_SIZE_BYTES));
}

AESCryptoAlgorithm::AESCryptoAlgorithm(const std::vector<uint8_t>& key)
{
    initializeKey(key);
}

AESCryptoAlgorithm::~AESCryptoAlgorithm()
{
    if (m_keyHandle != nullptr)
    {
        BCryptDestroyKey(m_keyHandle);
        m_keyHandle = nullptr;
    }
    if (m_algHandle != nullptr)
    {
        BCryptCloseAlgorithmProvider(m_algHandle, 0);
        m_algHandle = nullptr;
    }
}

void AESCryptoAlgorithm::initializeKey(const std::vector<uint8_t>& key)
{
    if (key.size() != AES_KEY_SIZE_BYTES)
    {
        throw std::invalid_argument("AES-256 requires a 32-byte key.");
    }

    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&m_algHandle, BCRYPT_AES_ALGORITHM, nullptr, 0)))
    {
        throw std::runtime_error("Failed to open CNG AES algorithm provider.");
    }

    // Configure CBC chaining mode matching .NET CipherMode.CBC.
    if (!BCRYPT_SUCCESS(BCryptSetProperty(
            m_algHandle,
            BCRYPT_CHAINING_MODE,
            reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_CBC)),
            static_cast<ULONG>(sizeof(BCRYPT_CHAIN_MODE_CBC)),
            0)))
    {
        throw std::runtime_error("Failed to set AES-CBC chaining mode.");
    }

    DWORD keyObjectSize = 0;
    DWORD cbData = 0;
    if (!BCRYPT_SUCCESS(BCryptGetProperty(
            m_algHandle,
            BCRYPT_OBJECT_LENGTH,
            reinterpret_cast<PUCHAR>(&keyObjectSize),
            sizeof(DWORD),
            &cbData,
            0)))
    {
        throw std::runtime_error("Failed to query AES key object length.");
    }

    m_keyObject.resize(keyObjectSize);

    if (!BCRYPT_SUCCESS(BCryptGenerateSymmetricKey(
            m_algHandle,
            &m_keyHandle,
            m_keyObject.data(),
            keyObjectSize,
            const_cast<PUCHAR>(key.data()),
            static_cast<ULONG>(key.size()),
            0)))
    {
        throw std::runtime_error("Failed to create AES symmetric key handle.");
    }
}

std::string AESCryptoAlgorithm::encrypt(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Generate a fresh random 16-byte IV per message so identical plaintexts yield distinct ciphertexts.
    const std::vector<uint8_t> iv = CryptoUtils::generateRandomBytes(AES_BLOCK_SIZE_BYTES);
    std::vector<uint8_t> workingIv = iv;

    const PUCHAR inputPtr = message.empty()
        ? nullptr
        : reinterpret_cast<PUCHAR>(const_cast<char*>(message.data()));
    const ULONG inputLen = static_cast<ULONG>(message.size());

    // First call queries the required output buffer size (including PKCS#7 block padding).
    ULONG cipherLen = 0;
    if (!BCRYPT_SUCCESS(BCryptEncrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            nullptr,
            workingIv.data(),
            static_cast<ULONG>(workingIv.size()),
            nullptr,
            0,
            &cipherLen,
            BCRYPT_BLOCK_PADDING)))
    {
        throw std::runtime_error("AES encrypt size query failed.");
    }

    std::vector<uint8_t> ciphertext(cipherLen);
    workingIv = iv; // Restore original IV because CNG updates the IV buffer in-place during CBC.

    ULONG bytesWritten = 0;
    if (!BCRYPT_SUCCESS(BCryptEncrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            nullptr,
            workingIv.data(),
            static_cast<ULONG>(workingIv.size()),
            ciphertext.data(),
            cipherLen,
            &bytesWritten,
            BCRYPT_BLOCK_PADDING)))
    {
        throw std::runtime_error("AES encryption failed.");
    }

    // Wire format: [16-byte IV][ciphertext]
    std::string output;
    output.reserve(AES_BLOCK_SIZE_BYTES + bytesWritten);
    output.append(reinterpret_cast<const char*>(iv.data()), AES_BLOCK_SIZE_BYTES);
    output.append(reinterpret_cast<const char*>(ciphertext.data()), bytesWritten);
    return output;
}

std::string AESCryptoAlgorithm::decrypt(const std::string& cipher)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (cipher.size() < AES_BLOCK_SIZE_BYTES * 2)
    {
        throw std::invalid_argument("AES ciphertext is too short (missing IV or ciphertext block).");
    }

    std::vector<uint8_t> workingIv(
        reinterpret_cast<const uint8_t*>(cipher.data()),
        reinterpret_cast<const uint8_t*>(cipher.data() + AES_BLOCK_SIZE_BYTES));

    const PUCHAR cipherPtr = reinterpret_cast<PUCHAR>(const_cast<char*>(cipher.data() + AES_BLOCK_SIZE_BYTES));
    const ULONG cipherLen = static_cast<ULONG>(cipher.size() - AES_BLOCK_SIZE_BYTES);

    // Query required plaintext buffer length.
    ULONG plainLen = 0;
    if (!BCRYPT_SUCCESS(BCryptDecrypt(
            m_keyHandle,
            cipherPtr,
            cipherLen,
            nullptr,
            workingIv.data(),
            static_cast<ULONG>(workingIv.size()),
            nullptr,
            0,
            &plainLen,
            BCRYPT_BLOCK_PADDING)))
    {
        throw std::runtime_error("AES decrypt size query failed.");
    }

    std::vector<uint8_t> plaintext(plainLen);
    std::memcpy(workingIv.data(), cipher.data(), AES_BLOCK_SIZE_BYTES);

    ULONG bytesWritten = 0;
    if (!BCRYPT_SUCCESS(BCryptDecrypt(
            m_keyHandle,
            cipherPtr,
            cipherLen,
            nullptr,
            workingIv.data(),
            static_cast<ULONG>(workingIv.size()),
            plaintext.data(),
            plainLen,
            &bytesWritten,
            BCRYPT_BLOCK_PADDING)))
    {
        throw std::runtime_error("AES decryption failed (invalid key, IV, or padding).");
    }

    return std::string(reinterpret_cast<const char*>(plaintext.data()), bytesWritten);
}
