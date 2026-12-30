#include "RSACryptoAlgorithm.h"
#include "CryptoUtils.h"
#include <stdexcept>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

RSACryptoAlgorithm::RSACryptoAlgorithm(ULONG keyBits)
{
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&m_algHandle, BCRYPT_RSA_ALGORITHM, nullptr, 0)))
    {
        throw std::runtime_error("Failed to open CNG RSA algorithm provider.");
    }

    if (!BCRYPT_SUCCESS(BCryptGenerateKeyPair(m_algHandle, &m_keyHandle, keyBits, 0)))
    {
        BCryptCloseAlgorithmProvider(m_algHandle, 0);
        m_algHandle = nullptr;
        throw std::runtime_error("Failed to generate RSA keypair.");
    }

    if (!BCRYPT_SUCCESS(BCryptFinalizeKeyPair(m_keyHandle, 0)))
    {
        BCryptDestroyKey(m_keyHandle);
        BCryptCloseAlgorithmProvider(m_algHandle, 0);
        m_keyHandle = nullptr;
        m_algHandle = nullptr;
        throw std::runtime_error("Failed to finalize RSA keypair.");
    }
}

RSACryptoAlgorithm::~RSACryptoAlgorithm()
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

std::string RSACryptoAlgorithm::encrypt(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    BCRYPT_OAEP_PADDING_INFO oaepInfo = {};
    oaepInfo.pszAlgId = BCRYPT_SHA256_ALGORITHM;
    oaepInfo.pbLabel = nullptr;
    oaepInfo.cbLabel = 0;

    const PUCHAR inputPtr = reinterpret_cast<PUCHAR>(const_cast<char*>(message.data()));
    const ULONG inputLen = static_cast<ULONG>(message.size());

    ULONG cipherLen = 0;
    if (!BCRYPT_SUCCESS(BCryptEncrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            &oaepInfo,
            nullptr,
            0,
            nullptr,
            0,
            &cipherLen,
            BCRYPT_PAD_OAEP)))
    {
        throw std::runtime_error("RSA-OAEP encrypt size query failed.");
    }

    std::vector<uint8_t> ciphertext(cipherLen);
    ULONG bytesWritten = 0;
    if (!BCRYPT_SUCCESS(BCryptEncrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            &oaepInfo,
            nullptr,
            0,
            ciphertext.data(),
            cipherLen,
            &bytesWritten,
            BCRYPT_PAD_OAEP)))
    {
        throw std::runtime_error("RSA-OAEP encryption failed.");
    }

    return std::string(reinterpret_cast<const char*>(ciphertext.data()), bytesWritten);
}

std::string RSACryptoAlgorithm::decrypt(const std::string& cipher)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    BCRYPT_OAEP_PADDING_INFO oaepInfo = {};
    oaepInfo.pszAlgId = BCRYPT_SHA256_ALGORITHM;
    oaepInfo.pbLabel = nullptr;
    oaepInfo.cbLabel = 0;

    const PUCHAR inputPtr = reinterpret_cast<PUCHAR>(const_cast<char*>(cipher.data()));
    const ULONG inputLen = static_cast<ULONG>(cipher.size());

    ULONG plainLen = 0;
    if (!BCRYPT_SUCCESS(BCryptDecrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            &oaepInfo,
            nullptr,
            0,
            nullptr,
            0,
            &plainLen,
            BCRYPT_PAD_OAEP)))
    {
        throw std::runtime_error("RSA-OAEP decrypt size query failed.");
    }

    std::vector<uint8_t> plaintext(plainLen);
    ULONG bytesWritten = 0;
    if (!BCRYPT_SUCCESS(BCryptDecrypt(
            m_keyHandle,
            inputPtr,
            inputLen,
            &oaepInfo,
            nullptr,
            0,
            plaintext.data(),
            plainLen,
            &bytesWritten,
            BCRYPT_PAD_OAEP)))
    {
        throw std::runtime_error("RSA-OAEP decryption failed.");
    }

    return std::string(reinterpret_cast<const char*>(plaintext.data()), bytesWritten);
}

void RSACryptoAlgorithm::exportPublicKeyBase64(
    std::string& outModulusBase64,
    std::string& outExponentBase64) const
{
    std::lock_guard<std::mutex> lock(m_mutex);

    ULONG blobSize = 0;
    if (!BCRYPT_SUCCESS(BCryptExportKey(
            m_keyHandle,
            nullptr,
            BCRYPT_RSAPUBLIC_BLOB,
            nullptr,
            0,
            &blobSize,
            0)))
    {
        throw std::runtime_error("Failed to query RSA public key blob size.");
    }

    std::vector<uint8_t> blob(blobSize);
    if (!BCRYPT_SUCCESS(BCryptExportKey(
            m_keyHandle,
            nullptr,
            BCRYPT_RSAPUBLIC_BLOB,
            blob.data(),
            blobSize,
            &blobSize,
            0)))
    {
        throw std::runtime_error("Failed to export RSA public key blob.");
    }

    // BCRYPT_RSAPUBLIC_BLOB layout: [BCRYPT_RSAKEY_BLOB header][PublicExponent][Modulus]
    const auto* header = reinterpret_cast<const BCRYPT_RSAKEY_BLOB*>(blob.data());
    const uint8_t* expPtr = blob.data() + sizeof(BCRYPT_RSAKEY_BLOB);
    const uint8_t* modPtr = expPtr + header->cbPublicExp;

    outExponentBase64 = CryptoUtils::toBase64(expPtr, header->cbPublicExp);
    outModulusBase64 = CryptoUtils::toBase64(modPtr, header->cbModulus);
}
