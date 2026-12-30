#include "AESCryptoAlgorithm.h"
#include "CryptoUtils.h"
#include <cstring>
#include <stdexcept>

#pragma comment(lib, "bcrypt.lib")

/**
 * @brief Constructs an AES-256-CBC cipher initialized with a fresh random 256-bit key.
 */
AESCryptoAlgorithm::AESCryptoAlgorithm()
{
    initializeKey(CryptoUtils::generateRandomBytes(AES_KEY_SIZE_BYTES));
}

/**
 * @brief Constructs an AES-256-CBC cipher initialized with an explicit 32-byte key.
 * @param key Raw 32-byte (256-bit) AES symmetric key.
 * @throws std::invalid_argument If key.size() != 32.
 */
AESCryptoAlgorithm::AESCryptoAlgorithm(const std::vector<uint8_t>& key)
{
    initializeKey(key);
}

/**
 * @brief Releases Windows CNG symmetric key and algorithm provider handles safely.
 */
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

/**
 * @brief Opens the Windows CNG AES provider, configures CBC mode, and imports @p key.
 * @param key 32-byte symmetric AES-256 key.
 * @throws std::invalid_argument If key length is invalid.
 * @throws std::runtime_error If any CNG initialization call fails.
 */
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

    // Configure Cipher Block Chaining (CBC) mode matching .NET CipherMode.CBC.
    if (!BCRYPT_SUCCESS(BCryptSetProperty(
            m_algHandle,
            BCRYPT_CHAINING_MODE,
            reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_CBC)),
            static_cast<ULONG>(sizeof(BCRYPT_CHAIN_MODE_CBC)),
            0)))
    {
        throw std::runtime_error("Failed to set AES-CBC chaining mode.");
    }

    // Query required internal buffer size for CNG's symmetric key object.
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

/**
 * @brief Encrypts @p message with AES-256-CBC, PKCS#7 padding, and a fresh random 16-byte IV.
 * @param message Raw plaintext byte string.
 * @return Wire-formatted ciphertext: [16-byte random IV][PKCS#7-padded ciphertext blocks].
 * @throws std::runtime_error If CNG encryption fails.
 */
std::string AESCryptoAlgorithm::encrypt(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Generate a unique 16-byte IV per message so identical plaintexts yield distinct ciphertexts.
    const std::vector<uint8_t> iv = CryptoUtils::generateRandomBytes(AES_BLOCK_SIZE_BYTES);
    std::vector<uint8_t> workingIv = iv;

    const PUCHAR inputPtr = message.empty()
        ? nullptr
        : reinterpret_cast<PUCHAR>(const_cast<char*>(message.data()));
    const ULONG inputLen = static_cast<ULONG>(message.size());

    // Pass 1: query exact output ciphertext length (including PKCS#7 block padding).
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
    // Restore original IV because BCryptEncrypt mutates the IV buffer in-place during CBC chaining.
    workingIv = iv;

    // Pass 2: perform AES-256-CBC encryption into the allocated ciphertext buffer.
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

/**
 * @brief Extracts the prepended 16-byte IV and decrypts AES-256-CBC PKCS#7 ciphertext.
 * @param cipher Byte string in format [16-byte IV][ciphertext].
 * @return Decrypted original plaintext byte string.
 * @throws std::invalid_argument If @p cipher is shorter than IV + one 16-byte block.
 * @throws std::runtime_error If CNG decryption or PKCS#7 unpadding fails.
 */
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

    // Pass 1: query required plaintext buffer length.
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
    // Re-copy the original 16-byte IV before Pass 2 because CNG updates workingIv in-place.
    std::memcpy(workingIv.data(), cipher.data(), AES_BLOCK_SIZE_BYTES);

    // Pass 2: perform AES-256-CBC decryption and strip PKCS#7 padding.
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
