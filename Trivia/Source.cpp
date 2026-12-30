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
     * @brief Runs built-in C++ unit self-tests for v1.0.4 Regex validation and v5.0.0/v5.0.1 Cryptography.
     *
     * Verifies password/email/address/phone/date regex patterns, OTP encryption with SQLite key
     * persistence, AES-256-CBC semantic security (unique IV per message), and RSA-2048 OAEP-SHA256.
     *
     * @return 0 if every assertion passes; throws std::runtime_error on the first failure.
     */
    int runSelfTests()
    {
        // Local assertion helper that prints pass status or aborts immediately on failure.
        auto require = [](bool condition, const char* label) {
            if (!condition)
            {
                throw std::runtime_error(std::string("Self-test failed: ") + label);
            }
            std::cout << "[PASS] " << label << std::endl;
        };

        // 1. Regex InputValidator tests (v1.0.4 bonus)
        require(InputValidator::isValidPassword("Strong1!"), "Password regex accepts valid password");
        require(!InputValidator::isValidPassword("weakpass"), "Password regex rejects missing upper/digit/symbol");
        require(InputValidator::isValidEmail("user1@cyber.org.il"), "Email regex accepts valid multi-level domain");
        require(InputValidator::isValidAddress("Herzl, 12, Tel Aviv"), "Address regex accepts Street, Apt, City");
        require(InputValidator::isValidPhone("050-1234567") && InputValidator::isValidPhone("03-7654321"), "Phone regex accepts mobile and landline");
        require(InputValidator::isValidBirthDate("29/02/2024") && !InputValidator::isValidBirthDate("29/02/2023"), "BirthDate regex validates leap years");

        // 2. One-Time Pad (OTP) cipher with SQLite DB key persistence (v5.0.0 bonus)
        SqliteDatabase& db = SqliteDatabase::getInstance();
        require(db.open(), "SQLite database opened for crypto self-test");
        {
            OTPCryptoAlgorithm otp(&db, "SELF_TEST_OTP_KEY", 32);
            const std::string msg = "Hello Trivia OTP with automatic key extension beyond 32 bytes!";
            const std::string cipher = otp.encrypt(msg);
            require(cipher != msg, "OTP ciphertext differs from plaintext");
            require(otp.decrypt(cipher) == msg, "OTP decrypt(encrypt(m)) == m");

            // Reload from DB in a fresh instance to confirm key persistence across restarts.
            OTPCryptoAlgorithm otpReloaded(&db, "SELF_TEST_OTP_KEY", 32);
            require(otpReloaded.decrypt(cipher) == msg, "OTP key persisted and reloaded from SQLite");
        }
        db.close();

        // 3. AES-256-CBC symmetric cipher via Windows CNG (v5.0.1 bonus)
        {
            AESCryptoAlgorithm aes;
            const std::string msg = "{\"username\":\"alice\",\"score\":500}";
            const std::string c1 = aes.encrypt(msg);
            const std::string c2 = aes.encrypt(msg);
            // Random 16-byte IV must make encrypting the same plaintext twice produce distinct ciphertexts.
            require(c1 != c2, "AES-256-CBC uses unique random IV per message");
            require(aes.decrypt(c1) == msg && aes.decrypt(c2) == msg, "AES-256-CBC decrypt(encrypt(m)) == m");
        }

        // 4. RSA-2048-OAEP-SHA256 asymmetric cipher via Windows CNG (v5.0.1 bonus)
        {
            RSACryptoAlgorithm rsa;
            std::string modB64;
            std::string expB64;
            rsa.exportPublicKeyBase64(modB64, expB64);
            require(!modB64.empty() && !expB64.empty(), "RSA-2048 exports public modulus and exponent");

            // Encrypt a simulated 32-byte AES session key and verify exact round-trip recovery.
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
 * @brief Application entry point for the Trivia multiplayer server.
 *
 * Launches built-in self-tests when invoked with "--self-test"; otherwise initializes
 * Winsock2 and runs the singleton Server loop until the operator types "EXIT".
 *
 * @param argc Number of command-line arguments.
 * @param argv Array of null-terminated command-line argument strings.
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

        // RAII guard ensures WSAStartup succeeds and WSACleanup always runs on exit.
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
