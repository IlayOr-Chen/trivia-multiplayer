#pragma comment (lib, "ws2_32.lib")

#include "WSAInitializer.h"
#include "AESCryptoAlgorithm.h"
#include "IDatabase.h"
#include "InputValidator.h"
#include "OTPCryptoAlgorithm.h"
#include "RSACryptoAlgorithm.h"
#include "Server.h"
#include <exception>
#include <iostream>
#include <string>

namespace
{
    /**
     * @brief Runs built-in unit self-tests for v1.0.4 Regex validation and v5.0.0/v5.0.1 Cryptography.
     * @return 0 if every assertion passes; 1 if any check fails.
     */
    int runSelfTests()
    {
        auto require = [](bool condition, const char* label) {
            if (!condition)
            {
                throw std::runtime_error(std::string("Self-test failed: ") + label);
            }
            std::cout << "[PASS] " << label << std::endl;
        };

        // 1. Regex InputValidator tests (v1.0.4)
        require(InputValidator::isValidPassword("Strong1!"), "Password regex accepts valid password");
        require(!InputValidator::isValidPassword("weakpass"), "Password regex rejects missing upper/digit/symbol");
        require(InputValidator::isValidEmail("user1@cyber.org.il"), "Email regex accepts valid multi-level domain");
        require(InputValidator::isValidAddress("Herzl, 12, Tel Aviv"), "Address regex accepts Street, Apt, City");
        require(InputValidator::isValidPhone("050-1234567") && InputValidator::isValidPhone("03-7654321"), "Phone regex accepts mobile and landline");
        require(InputValidator::isValidBirthDate("29/02/2024") && !InputValidator::isValidBirthDate("29/02/2023"), "BirthDate regex validates leap years");

        // 2. OTP with SQLite DB key persistence (v5.0.0)
        SqliteDatabase& db = SqliteDatabase::getInstance();
        require(db.open(), "SQLite database opened for crypto self-test");
        {
            OTPCryptoAlgorithm otp(&db, "SELF_TEST_OTP_KEY", 32);
            const std::string msg = "Hello Trivia OTP with automatic key extension beyond 32 bytes!";
            const std::string cipher = otp.encrypt(msg);
            require(cipher != msg, "OTP ciphertext differs from plaintext");
            require(otp.decrypt(cipher) == msg, "OTP decrypt(encrypt(m)) == m");

            // Reload from DB in a fresh instance and verify identical decryption.
            OTPCryptoAlgorithm otpReloaded(&db, "SELF_TEST_OTP_KEY", 32);
            require(otpReloaded.decrypt(cipher) == msg, "OTP key persisted and reloaded from SQLite");
        }
        db.close();

        // 3. AES-256-CBC via Windows CNG (v5.0.1)
        {
            AESCryptoAlgorithm aes;
            const std::string msg = "{\"username\":\"alice\",\"score\":500}";
            const std::string c1 = aes.encrypt(msg);
            const std::string c2 = aes.encrypt(msg);
            require(c1 != c2, "AES-256-CBC uses unique random IV per message");
            require(aes.decrypt(c1) == msg && aes.decrypt(c2) == msg, "AES-256-CBC decrypt(encrypt(m)) == m");
        }

        // 4. RSA-2048-OAEP-SHA256 via Windows CNG (v5.0.1)
        {
            RSACryptoAlgorithm rsa;
            std::string modB64;
            std::string expB64;
            rsa.exportPublicKeyBase64(modB64, expB64);
            require(!modB64.empty() && !expB64.empty(), "RSA-2048 exports public modulus and exponent");

            const std::string sessionKey(32, 'K');
            const std::string cipher = rsa.encrypt(sessionKey);
            require(cipher.size() == 256, "RSA-2048 produces 256-byte ciphertext block");
            require(rsa.decrypt(cipher) == sessionKey, "RSA-2048 decrypt(encrypt(m)) == m");
        }

        std::cout << "All C++ server self-tests passed." << std::endl;
        return 0;
    }
}

/**
 * @brief Entry point for the Trivia multiplayer server (supports --self-test mode).
 * @param argc Command-line argument count.
 * @param argv Command-line argument values.
 * @return 0 on clean exit; 1 if a fatal exception occurs.
 */
int main(int argc, char* argv[])
{
    try
    {
        if (argc > 1 && std::string(argv[1]) == "--self-test")
        {
            return runSelfTests();
        }

        WSAInitializer wsaInit;
        Server::getInstance().run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal server error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
