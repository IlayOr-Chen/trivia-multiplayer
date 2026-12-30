#pragma once

#include <list>
#include <mutex>
#include <string>
#include <vector>
#include "ProtocolConstants.h"
#include "Questions.h"
#include "sqlite3.h"

/**
 * @brief Abstract persistence interface for users, trivia questions, statistics, and keys.
 *
 * Decouples business logic managers from any specific storage backend (SQLite, MongoDB, etc.).
 */
class IDataBase
{
public:
    virtual ~IDataBase() = default;

    /**
     * @brief Opens the database connection and initializes schema tables if needed.
     * @return True if opened and initialized successfully; otherwise false.
     */
    virtual bool open() = 0;

    /**
     * @brief Closes the active database connection.
     * @return True if a connection was open and closed; otherwise false.
     */
    virtual bool close() = 0;

    /**
     * @brief Checks whether a username is already registered.
     * @param username Username to search for.
     * @return Protocol::STATUS_OK if found, Protocol::STATUS_FAIL if not, or Protocol::DB_ERROR.
     */
    virtual int doesUserExists(const std::string& username) = 0;

    /**
     * @brief Verifies whether the provided password matches the stored password for a user.
     * @param username Registered username.
     * @param password Candidate password.
     * @return Protocol::STATUS_OK if matched, Protocol::STATUS_FAIL if not, or Protocol::DB_ERROR.
     */
    virtual int doesPasswordMatch(const std::string& username, const std::string& password) = 0;

    /**
     * @brief Registers a new user record in the database.
     * @param username Unique username.
     * @param password User password.
     * @param email User email address.
     * @param address Optional residential address (Street, Apt, City).
     * @param phone Optional phone number (prefix-number).
     * @param birthDate Optional birth date (DD/MM/YYYY or DD.MM.YYYY).
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    virtual int addNewUser(
        const std::string& username,
        const std::string& password,
        const std::string& email,
        const std::string& address = "",
        const std::string& phone = "",
        const std::string& birthDate = "") = 0;

    /**
     * @brief Retrieves up to @p num random trivia questions from the database.
     * @param num Requested number of questions.
     * @return List of Question objects.
     */
    virtual std::list<Question> getQuestions(int num) = 0;

    /**
     * @brief Inserts a new multiple-choice question into the database.
     * @param question Question prompt text.
     * @param correctAnswer Correct answer text.
     * @param ans2 First distractor answer.
     * @param ans3 Second distractor answer.
     * @param ans4 Third distractor answer.
     * @return True if inserted successfully; otherwise false.
     */
    virtual bool addQuestion(
        const std::string& question,
        const std::string& correctAnswer,
        const std::string& ans2,
        const std::string& ans3,
        const std::string& ans4) = 0;

    /**
     * @brief Persists a player's aggregated results from a completed game.
     * @param username Player username.
     * @param correctAnswers Number of correct answers in the game.
     * @param totalAnswers Total answers attempted in the game.
     * @param avgAnswerTime Average seconds spent per question in the game.
     * @param score Calculated game score.
     * @return True if persisted successfully; otherwise false.
     */
    virtual bool submitGameStatistics(
        const std::string& username,
        int correctAnswers,
        int totalAnswers,
        float avgAnswerTime,
        int score) = 0;

    /**
     * @brief Returns a player's overall average answer time across all games.
     * @param name Player username.
     * @return Average answer time in seconds, or 0.0f if no games played.
     */
    virtual float getPlayerAverageAnswerTime(const std::string& name) = 0;

    /**
     * @brief Returns the total number of correct answers submitted by a player.
     * @param name Player username.
     * @return Sum of correct answers across all games.
     */
    virtual int getNumOfCorrectAnswers(const std::string& name) = 0;

    /**
     * @brief Returns the total number of questions answered by a player.
     * @param name Player username.
     * @return Sum of total answers across all games.
     */
    virtual int getNumOfTotalAnswers(const std::string& name) = 0;

    /**
     * @brief Returns the total number of games played by a player.
     * @param name Player username.
     * @return Count of recorded games for the player.
     */
    virtual int getNumOfPlayerGames(const std::string& name) = 0;

    /**
     * @brief Returns the cumulative score of a player across all games.
     * @param name Player username.
     * @return Total player score.
     */
    virtual int getPlayerScore(const std::string& name) = 0;

    /**
     * @brief Returns the top players ranked by cumulative score.
     * @return Alternating vector of [username, scoreString, ...].
     */
    virtual std::vector<std::string> getHighScore() = 0;

    /**
     * @brief Persists or updates a named cryptographic key in the database (v5.0.0 bonus).
     * @param keyName Unique identifier for the key (e.g., "OTP_DEFAULT").
     * @param keyHex Hex-encoded key bytes.
     * @return True if saved successfully; otherwise false.
     */
    virtual bool saveCryptoKey(const std::string& keyName, const std::string& keyHex) = 0;

    /**
     * @brief Loads a named cryptographic key from the database.
     * @param keyName Unique identifier for the key.
     * @return Hex-encoded key string, or empty string if not found.
     */
    virtual std::string loadCryptoKey(const std::string& keyName) = 0;
};

/**
 * @brief Thread-safe SQLite implementation of IDataBase using the Meyers Singleton pattern.
 *
 * All queries use parameterized SQLite prepared statements to prevent SQL injection,
 * and a mutex serializes concurrent access across worker threads.
 */
class SqliteDatabase : public IDataBase
{
public:
    /**
     * @brief Returns the single process-wide SqliteDatabase instance (v1.0.4 Singleton bonus).
     * @return Reference to the singleton SqliteDatabase instance.
     */
    static SqliteDatabase& getInstance();

    SqliteDatabase(const SqliteDatabase&) = delete;
    SqliteDatabase& operator=(const SqliteDatabase&) = delete;

    bool open() override;
    bool close() override;

    int doesUserExists(const std::string& username) override;
    int doesPasswordMatch(const std::string& username, const std::string& password) override;
    int addNewUser(
        const std::string& username,
        const std::string& password,
        const std::string& email,
        const std::string& address = "",
        const std::string& phone = "",
        const std::string& birthDate = "") override;

    std::list<Question> getQuestions(int num) override;
    bool addQuestion(
        const std::string& question,
        const std::string& correctAnswer,
        const std::string& ans2,
        const std::string& ans3,
        const std::string& ans4) override;

    bool submitGameStatistics(
        const std::string& username,
        int correctAnswers,
        int totalAnswers,
        float avgAnswerTime,
        int score) override;

    float getPlayerAverageAnswerTime(const std::string& name) override;
    int getNumOfCorrectAnswers(const std::string& name) override;
    int getNumOfTotalAnswers(const std::string& name) override;
    int getNumOfPlayerGames(const std::string& name) override;
    int getPlayerScore(const std::string& name) override;
    std::vector<std::string> getHighScore() override;

    bool saveCryptoKey(const std::string& keyName, const std::string& keyHex) override;
    std::string loadCryptoKey(const std::string& keyName) override;

private:
    SqliteDatabase() = default;
    ~SqliteDatabase() override;

    /**
     * @brief Creates required tables and migrates legacy columns if absent.
     * @return True if schema initialization succeeded.
     */
    bool initializeSchemaLocked();

    /**
     * @brief Seeds default trivia questions when the QUESTIONS table is empty.
     */
    void seedDefaultQuestionsLocked();

    /**
     * @brief Executes a parameterized query returning a single floating-point value.
     * @param sql Parameterized SQL query with one text placeholder (?).
     * @param param Text value bound to placeholder 1.
     * @return Resulting float value, or 0.0f on failure/NULL.
     */
    float querySingleFloatLocked(const std::string& sql, const std::string& param);

    /**
     * @brief Executes a parameterized query returning a single integer value.
     * @param sql Parameterized SQL query with one text placeholder (?).
     * @param param Text value bound to placeholder 1.
     * @return Resulting integer value, or 0 on failure/NULL.
     */
    int querySingleIntLocked(const std::string& sql, const std::string& param);

    /**
     * @brief Internal helper that checks user existence while m_mutex is already held.
     * @param username Username to check.
     * @return Protocol::STATUS_OK, Protocol::STATUS_FAIL, or Protocol::DB_ERROR.
     */
    int doesUserExistsLocked(const std::string& username);

    sqlite3* m_db = nullptr;
    std::mutex m_mutex;
};
