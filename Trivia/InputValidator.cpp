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

bool InputValidator::isValidUsername(const std::string& username)
{
    static const std::regex pattern("^[A-Za-z0-9_]{2,32}$");
    return std::regex_match(username, pattern);
}

bool InputValidator::isValidPassword(const std::string& password)
{
    // Enforce >= 8 chars with at least one uppercase, lowercase, digit, and allowed symbol.
    static const std::regex pattern("^(?=.*[A-Z])(?=.*[a-z])(?=.*\\d)(?=.*[!@#$%^&*]).{8,}$");
    return std::regex_match(password, pattern);
}

bool InputValidator::isValidEmail(const std::string& email)
{
    static const std::regex pattern("^[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\\.[A-Za-z0-9-]+)+$");
    return std::regex_match(email, pattern);
}

bool InputValidator::isValidAddress(const std::string& address)
{
    // Matches "Street, Apt, City" where Street/City are alphabetic and Apt is numeric.
    static const std::regex pattern("^[A-Za-z]+(?: [A-Za-z]+)*,\\s*\\d+,\\s*[A-Za-z]+(?: [A-Za-z]+)*$");
    return std::regex_match(address, pattern);
}

bool InputValidator::isValidPhone(const std::string& phone)
{
    // Matches Israeli landline (02/03/04/08/09-XXXXXXX) or mobile (05X-XXXXXXX).
    static const std::regex pattern("^(0[23489]|05\\d)-\\d{7}$");
    return std::regex_match(phone, pattern);
}

bool InputValidator::isValidBirthDate(const std::string& birthDate)
{
    // Capture DD, separator ('.' or '/'), MM, and YYYY; backreference \2 guarantees identical separators.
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

    // Check exact maximum days for the given month (accounting for leap years).
    static const int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int maxDays = daysInMonth[month - 1];
    const bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && isLeapYear)
    {
        maxDays = 29;
    }

    return day <= maxDays;
}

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
