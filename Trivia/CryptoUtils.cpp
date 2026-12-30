#include "CryptoUtils.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <bcrypt.h>
#include <stdexcept>

#pragma comment(lib, "bcrypt.lib")

namespace CryptoUtils
{
    namespace
    {
        constexpr const char* HEX_DIGITS = "0123456789abcdef";
        constexpr const char* BASE64_TABLE =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        int hexCharToNibble(char c)
        {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
            if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
            throw std::invalid_argument("Invalid hexadecimal character.");
        }
    }

    std::vector<uint8_t> generateRandomBytes(size_t length)
    {
        std::vector<uint8_t> buffer(length);
        if (length == 0)
        {
            return buffer;
        }

        const NTSTATUS status = BCryptGenRandom(
            nullptr,
            buffer.data(),
            static_cast<ULONG>(length),
            BCRYPT_USE_SYSTEM_PREFERRED_RNG);

        if (!BCRYPT_SUCCESS(status))
        {
            throw std::runtime_error("BCryptGenRandom failed.");
        }
        return buffer;
    }

    std::string toHex(const uint8_t* data, size_t length)
    {
        std::string out;
        out.reserve(length * 2);
        for (size_t i = 0; i < length; ++i)
        {
            out.push_back(HEX_DIGITS[(data[i] >> 4) & 0x0F]);
            out.push_back(HEX_DIGITS[data[i] & 0x0F]);
        }
        return out;
    }

    std::vector<uint8_t> fromHex(const std::string& hex)
    {
        if (hex.size() % 2 != 0)
        {
            throw std::invalid_argument("Hex string must have an even length.");
        }

        std::vector<uint8_t> out;
        out.reserve(hex.size() / 2);
        for (size_t i = 0; i < hex.size(); i += 2)
        {
            const uint8_t high = static_cast<uint8_t>(hexCharToNibble(hex[i]));
            const uint8_t low = static_cast<uint8_t>(hexCharToNibble(hex[i + 1]));
            out.push_back(static_cast<uint8_t>((high << 4) | low));
        }
        return out;
    }

    std::string toBase64(const uint8_t* data, size_t length)
    {
        std::string out;
        out.reserve(((length + 2) / 3) * 4);

        size_t i = 0;
        while (i + 3 <= length)
        {
            const uint32_t triple =
                (static_cast<uint32_t>(data[i]) << 16) |
                (static_cast<uint32_t>(data[i + 1]) << 8) |
                static_cast<uint32_t>(data[i + 2]);

            out.push_back(BASE64_TABLE[(triple >> 18) & 0x3F]);
            out.push_back(BASE64_TABLE[(triple >> 12) & 0x3F]);
            out.push_back(BASE64_TABLE[(triple >> 6) & 0x3F]);
            out.push_back(BASE64_TABLE[triple & 0x3F]);
            i += 3;
        }

        const size_t remaining = length - i;
        if (remaining == 1)
        {
            const uint32_t triple = static_cast<uint32_t>(data[i]) << 16;
            out.push_back(BASE64_TABLE[(triple >> 18) & 0x3F]);
            out.push_back(BASE64_TABLE[(triple >> 12) & 0x3F]);
            out.push_back('=');
            out.push_back('=');
        }
        else if (remaining == 2)
        {
            const uint32_t triple =
                (static_cast<uint32_t>(data[i]) << 16) |
                (static_cast<uint32_t>(data[i + 1]) << 8);
            out.push_back(BASE64_TABLE[(triple >> 18) & 0x3F]);
            out.push_back(BASE64_TABLE[(triple >> 12) & 0x3F]);
            out.push_back(BASE64_TABLE[(triple >> 6) & 0x3F]);
            out.push_back('=');
        }

        return out;
    }

    std::vector<uint8_t> fromBase64(const std::string& encoded)
    {
        static const int decodeMap[256] = {
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
            52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
            -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
            15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
            -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
            41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
        };

        std::vector<uint8_t> out;
        out.reserve((encoded.size() * 3) / 4);

        uint32_t accumulator = 0;
        int bitCount = -8;
        for (unsigned char c : encoded)
        {
            if (c == '=')
            {
                break;
            }
            if (c == '\r' || c == '\n' || c == ' ' || c == '\t')
            {
                continue;
            }
            const int val = decodeMap[c];
            if (val == -1)
            {
                throw std::invalid_argument("Invalid Base64 character.");
            }
            accumulator = (accumulator << 6) | static_cast<uint32_t>(val);
            bitCount += 6;
            if (bitCount >= 0)
            {
                out.push_back(static_cast<uint8_t>((accumulator >> bitCount) & 0xFF));
                bitCount -= 8;
            }
        }

        return out;
    }
}
