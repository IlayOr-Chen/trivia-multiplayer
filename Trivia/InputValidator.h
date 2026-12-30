#pragma once

#include <string>

/**
 * @brief Validates user registration fields using regular expressions (v1.0.4 bonus).
 *
 * Enforces formatting rules for usernames, passwords, email addresses,
 * residential addresses, Israeli phone numbers, and birth dates.
 */
class InputValidator
{
public:
    /**
     * @brief Checks whether a username is valid (2-32 alphanumeric or underscore characters).
     * @param username Candidate username string.
     * @return True if the username matches the required pattern; otherwise false.
     */
    static bool isValidUsername(const std::string& username);

    /**
     * @brief Checks whether a password meets complexity requirements.
     *
     * Requires at least 8 characters including uppercase, lowercase, a digit,
     * and one special character from: ! @ # $ % ^ & *
     *
     * @param password Candidate password string.
     * @return True if valid; otherwise false.
     */
    static bool isValidPassword(const std::string& password);

    /**
     * @brief Checks whether an email address matches standard local@domain.tld syntax.
     * @param email Candidate email string.
     * @return True if valid; otherwise false.
     */
    static bool isValidEmail(const std::string& email);

    /**
     * @brief Checks whether a residential address follows the "(Street, Apt, City)" pattern.
     *
     * Street and City must contain letters/spaces only; Apt must be digits only.
     *
     * @param address Candidate address string (e.g., "Herzl, 12, Tel Aviv").
     * @return True if valid; otherwise false.
     */
    static bool isValidAddress(const std::string& address);

    /**
     * @brief Checks whether a phone number follows prefix-number format.
     *
     * Prefix starts with 0 and is either 2 digits (city landline, e.g. 02/03/04/08/09)
     * or 3 digits (mobile, e.g. 050/052/054), followed by '-' and 7 digits.
     *
     * @param phone Candidate phone number string (e.g., "050-1234567").
     * @return True if valid; otherwise false.
     */
    static bool isValidPhone(const std::string& phone);

    /**
     * @brief Checks whether a birth date matches DD/MM/YYYY or DD.MM.YYYY with valid ranges.
     * @param birthDate Candidate birth date string.
     * @return True if valid; otherwise false.
     */
    static bool isValidBirthDate(const std::string& birthDate);

    /**
     * @brief Validates all signup fields and returns an actionable error message if any fail.
     *
     * Optional extended fields (address, phone, birthDate) are validated when provided.
     *
     * @param username Candidate username.
     * @param password Candidate password.
     * @param email Candidate email address.
     * @param address Candidate residential address (optional if empty).
     * @param phone Candidate phone number (optional if empty).
     * @param birthDate Candidate birth date (optional if empty).
     * @return Empty string if all fields are valid; otherwise a descriptive error message.
     */
    static std::string validateSignupFields(
        const std::string& username,
        const std::string& password,
        const std::string& email,
        const std::string& address,
        const std::string& phone,
        const std::string& birthDate);
};
