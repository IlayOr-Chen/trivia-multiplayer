#include "InputValidator.h"
#include <regex>

namespace
{
    constexpr int MIN_VALID_YEAR = 1900;
    constexpr int MAX_VALID_YEAR = 2026;
    constexpr int MIN_MONTH = 1;
    constexpr int MAX_MONTH = 12;
    constexpr int MIN_DAY = 1;
    constexpr int MAX_DAY = 31;
}

/**
 * @brief Validates that a username consists of 2 to 32 alphanumeric or underscore characters.
 * @param username Candidate username string.
 * @return True if valid; otherwise false.
 */
bool InputValidator::isValidUsername(const std::string& username)
{
    static const std::regex pattern("^[A-Za-z0-9_]{2,32}$");
    return std::regex_match(username, pattern);
}

/**
 * @brief Validates password complexity using positive lookahead regex assertions.
 *
 * Enforces a minimum of 8 characters containing at least one uppercase letter,
 * one lowercase letter, one digit, and one symbol from !@#$%^&*.
 *
 * @param password Candidate password string.
 * @return True if the password meets all complexity requirements; otherwise false.
 */
bool InputValidator::isValidPassword(const std::string& password)
{
    static const std::regex pattern("^(?=.*[A-Z])(?=.*[a-z])(?=.*\\d)(?=.*[!@#$%^&*]).{8,}$");
    return std::regex_match(password, pattern);
}

/**
 * @brief Validates email syntax (alphanumeric local-part, '@', and dot-separated domain labels).
 * @param email Candidate email address string.
 * @return True if valid; otherwise false.
 */
bool InputValidator::isValidEmail(const std::string& email)
{
    static const std::regex pattern("^[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\\.[A-Za-z0-9-]+)+$");
    return std::regex_match(email, pattern);
}

/**
 * @brief Validates a residential address formatted as "Street, AptNumber, City".
 * @param address Candidate address string.
 * @return True if Street and City are alphabetic and AptNumber is numeric; otherwise false.
 */
bool InputValidator::isValidAddress(const std::string& address)
{
    static const std::regex pattern("^[A-Za-z]+(?: [A-Za-z]+)*,\\s*\\d+,\\s*[A-Za-z]+(?: [A-Za-z]+)*$");
    return std::regex_match(address, pattern);
}

/**
 * @brief Validates an Israeli landline (0X-XXXXXXX) or mobile (05X-XXXXXXX) phone number.
 * @param phone Candidate phone number string.
 * @return True if valid; otherwise false.
 */
bool InputValidator::isValidPhone(const std::string& phone)
{
    static const std::regex pattern("^(0[23489]|05\\d)-\\d{7}$");
    return std::regex_match(phone, pattern);
}

/**
 * @brief Validates a birth date string in DD/MM/YYYY or DD.MM.YYYY format with calendar checks.
 * @param birthDate Candidate birth date string.
 * @return True if syntax, month bounds, and leap-year day count are valid; otherwise false.
 */
bool InputValidator::isValidBirthDate(const std::string& birthDate)
{
    // Capture DD, separator ('.' or '/'), MM, and YYYY; backreference \2 enforces matching separators.
    static const std::regex pattern("^(\\d{2})([./])(\\d{2})\\2(\\d{4})$");
    std::smatch match;
    if (!std::regex_match(birthDate, match, pattern))
    {
        return false;
    }

    const int day = std::stoi(match[1].str());
    const int month = std::stoi(match[3].str());
    const int year = std::stoi(match[4].str());

    if (year < MIN_VALID_YEAR || year > MAX_VALID_YEAR ||
        month < MIN_MONTH || month > MAX_MONTH ||
        day < MIN_DAY || day > MAX_DAY)
    {
        return false;
    }

    // Verify day does not exceed the exact length of the specified month (including Gregorian leap years).
    static const int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int maxDays = daysInMonth[month - 1];
    const bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && isLeapYear)
    {
        maxDays = 29;
    }

    return day <= maxDays;
}

/**
 * @brief Runs all signup field validators and returns the first failing validation reason.
 * @param username Candidate username.
 * @param password Candidate password.
 * @param email Candidate email address.
 * @param address Optional residential address (validated only if non-empty).
 * @param phone Optional phone number (validated only if non-empty).
 * @param birthDate Optional birth date (validated only if non-empty).
 * @return Empty string if all fields pass; otherwise a human-readable validation error message.
 */
std::string InputValidator::validateSignupFields(
    const std::string& username,
    const std::string& password,
    const std::string& email,
    const std::string& address,
    const std::string& phone,
    const std::string& birthDate)
{
    if (!isValidUsername(username))
    {
        return "Invalid username: use 2-32 letters, digits, or underscores.";
    }
    if (!isValidPassword(password))
    {
        return "Invalid password: minimum 8 characters with uppercase, lowercase, digit, and symbol (!@#$%^&*).";
    }
    if (!isValidEmail(email))
    {
        return "Invalid email format (expected user@domain.tld).";
    }
    if (!address.empty() && !isValidAddress(address))
    {
        return "Invalid address format (expected: Street, AptNumber, City).";
    }
    if (!phone.empty() && !isValidPhone(phone))
    {
        return "Invalid phone format (expected: 05X-XXXXXXX or 0X-XXXXXXX).";
    }
    if (!birthDate.empty() && !isValidBirthDate(birthDate))
    {
        return "Invalid birth date format (expected: DD/MM/YYYY or DD.MM.YYYY).";
    }

    return "";
}
