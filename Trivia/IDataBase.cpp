#include "IDatabase.h"
#include <iostream>

/**
 * @brief Returns the single process-wide SqliteDatabase instance (thread-safe Meyers Singleton).
 * @return Reference to the unique SqliteDatabase instance.
 */
SqliteDatabase& SqliteDatabase::getInstance()
{
    static SqliteDatabase instance;
    return instance;
}

/**
 * @brief Ensures the underlying SQLite connection is closed on process teardown.
 */
SqliteDatabase::~SqliteDatabase()
{
    close();
}

/**
 * @brief Opens Trivia.db, creates/migrates all schema tables, and seeds default trivia questions.
 * @return True if the database opened and initialized successfully; otherwise false.
 */
bool SqliteDatabase::open()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_db != nullptr)
    {
        return true;
    }

    const int res = sqlite3_open(Protocol::DEFAULT_DB_NAME, &m_db);
    if (res != SQLITE_OK)
    {
        std::cerr << "Failed to open SQLite database: "
                  << (m_db ? sqlite3_errmsg(m_db) : "unknown error") << std::endl;
        if (m_db != nullptr)
        {
            sqlite3_close(m_db);
            m_db = nullptr;
        }
        return false;
    }

    if (!initializeSchemaLocked())
    {
        return false;
    }

    seedDefaultQuestionsLocked();
    return true;
}

/**
 * @brief Closes the active SQLite database connection if open.
 * @return True if an open connection was closed; false if already closed.
 */
bool SqliteDatabase::close()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_db != nullptr)
    {
        sqlite3_close(m_db);
        m_db = nullptr;
        return true;
    }

    return false;
}

/**
 * @brief Creates required tables (USERS, QUESTIONS, GAME_STATISTICS, CRYPTO_KEYS) and migrates legacy columns.
 *
 * Caller must hold m_mutex before invoking this helper.
 *
 * @return True if all CREATE TABLE statements succeeded; otherwise false.
 */
bool SqliteDatabase::initializeSchemaLocked()
{
    const char* createUsersSql =
        "CREATE TABLE IF NOT EXISTS USERS ("
        "USERNAME TEXT PRIMARY KEY NOT NULL, "
        "PASSWORD TEXT NOT NULL, "
        "EMAIL TEXT NOT NULL, "
        "ADDRESS TEXT DEFAULT '', "
        "PHONE TEXT DEFAULT '', "
        "BIRTH_DATE TEXT DEFAULT '');";

    const char* createQuestionsSql =
        "CREATE TABLE IF NOT EXISTS QUESTIONS ("
        "QID INTEGER PRIMARY KEY AUTOINCREMENT, "
        "QUESTION TEXT NOT NULL, "
        "CORRECT_ANS TEXT NOT NULL, "
        "ANS2 TEXT NOT NULL, "
        "ANS3 TEXT NOT NULL, "
        "ANS4 TEXT NOT NULL);";

    const char* createStatsSql =
        "CREATE TABLE IF NOT EXISTS GAME_STATISTICS ("
        "STAT_ID INTEGER PRIMARY KEY AUTOINCREMENT, "
        "USERNAME TEXT NOT NULL, "
        "CORRECT_ANSWERS INTEGER NOT NULL, "
        "TOTAL_ANSWERS INTEGER NOT NULL, "
        "AVG_ANSWER_TIME REAL NOT NULL, "
        "SCORE INTEGER NOT NULL, "
        "FOREIGN KEY(USERNAME) REFERENCES USERS(USERNAME));";

    const char* createCryptoKeysSql =
        "CREATE TABLE IF NOT EXISTS CRYPTO_KEYS ("
        "KEY_NAME TEXT PRIMARY KEY NOT NULL, "
        "KEY_HEX TEXT NOT NULL);";

    const char* statements[] = { createUsersSql, createQuestionsSql, createStatsSql, createCryptoKeysSql };
    for (const char* sql : statements)
    {
        char* errMsg = nullptr;
        if (sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK)
        {
            std::cerr << "Schema initialization error: " << (errMsg ? errMsg : "unknown") << std::endl;
            sqlite3_free(errMsg);
            return false;
        }
    }

    // Safely migrate pre-existing USERS tables created prior to v1.0.4 bonus columns;
    // SQLite ignores duplicate-column errors cleanly when columns already exist.
    const char* migrations[] = {
        "ALTER TABLE USERS ADD COLUMN ADDRESS TEXT DEFAULT '';",
        "ALTER TABLE USERS ADD COLUMN PHONE TEXT DEFAULT '';",
        "ALTER TABLE USERS ADD COLUMN BIRTH_DATE TEXT DEFAULT '';"
    };
    for (const char* alterSql : migrations)
    {
        sqlite3_exec(m_db, alterSql, nullptr, nullptr, nullptr);
    }

    return true;
}

/**
 * @brief Populates 20 default trivia questions whenever the QUESTIONS table is empty.
 *
 * Caller must hold m_mutex before invoking this helper.
 */
void SqliteDatabase::seedDefaultQuestionsLocked()
{
    sqlite3_stmt* countStmt = nullptr;
    int existingCount = 0;

    if (sqlite3_prepare_v2(m_db, "SELECT COUNT(*) FROM QUESTIONS;", -1, &countStmt, nullptr) == SQLITE_OK)
    {
        if (sqlite3_step(countStmt) == SQLITE_ROW)
        {
            existingCount = sqlite3_column_int(countStmt, 0);
        }
        sqlite3_finalize(countStmt);
    }

    // Skip seeding if questions are already present (preserves user-added questions).
    if (existingCount > 0)
    {
        return;
    }

    struct SeedRow
    {
        const char* question;
        const char* correct;
        const char* wrong1;
        const char* wrong2;
        const char* wrong3;
    };

    const SeedRow defaultQuestions[] = {
        { "What is the time complexity of binary search on a sorted array of size N?", "O(log N)", "O(N)", "O(N log N)", "O(1)" },
        { "Which transport-layer protocol provides reliable, ordered byte-stream delivery?", "TCP", "UDP", "ICMP", "ARP" },
        { "What does HTTP status code 404 indicate?", "Not Found", "Unauthorized", "Internal Server Error", "Bad Gateway" },
        { "Which data structure operates in Last-In, First-Out (LIFO) order?", "Stack", "Queue", "Heap", "Hash Table" },
        { "Which cryptographic algorithm uses an asymmetric public/private key pair?", "RSA", "AES", "ChaCha20", "One-Time Pad" },
        { "What is the default port number for HTTPS traffic?", "443", "80", "22", "53" },
        { "In C++, which keyword guarantees a derived method overrides a base virtual method?", "override", "virtual", "explicit", "final" },
        { "Which planet in our solar system has the most confirmed moons?", "Saturn", "Mars", "Venus", "Mercury" },
        { "What is the chemical symbol for Gold?", "Au", "Ag", "Gd", "Go" },
        { "Who is credited with inventing the World Wide Web in 1989?", "Tim Berners-Lee", "Alan Turing", "Linus Torvalds", "Dennis Ritchie" },
        { "Which SQL clause is used to filter rows returned by a SELECT query?", "WHERE", "GROUP BY", "ORDER BY", "HAVING" },
        { "How many bits are in an IPv4 address?", "32", "64", "128", "16" },
        { "What is the capital city of Australia?", "Canberra", "Sydney", "Melbourne", "Brisbane" },
        { "Which C++ synchronization primitive provides RAII-based mutex locking?", "std::lock_guard", "std::thread", "std::atomic", "std::future" },
        { "In symmetric block ciphers like AES-CBC, what is the purpose of an IV?", "Ensure identical plaintexts produce different ciphertexts", "Compress the plaintext", "Verify user passwords", "Sign the message" },
        { "Which design pattern ensures a class has only one global instance?", "Singleton", "Observer", "Decorator", "Adapter" },
        { "What is the largest ocean on Earth?", "Pacific Ocean", "Atlantic Ocean", "Indian Ocean", "Arctic Ocean" },
        { "Which programming language was created by Bjarne Stroustrup?", "C++", "C#", "Python", "Java" },
        { "What does DNS translate domain names into?", "IP addresses", "MAC addresses", "Port numbers", "SSL certificates" },
        { "Which gas makes up approximately 78% of Earth's atmosphere?", "Nitrogen", "Oxygen", "Carbon Dioxide", "Argon" }
    };

    const char* insertSql =
        "INSERT INTO QUESTIONS (QUESTION, CORRECT_ANS, ANS2, ANS3, ANS4) VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, insertSql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return;
    }

    // Reuse a single prepared statement across all seed rows for efficiency.
    for (const SeedRow& row : defaultQuestions)
    {
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        sqlite3_bind_text(stmt, 1, row.question, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, row.correct, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, row.wrong1, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 4, row.wrong2, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 5, row.wrong3, -1, SQLITE_STATIC);
        sqlite3_step(stmt);
    }

    sqlite3_finalize(stmt);
}

/**
 * @brief Internal helper checking whether @p username exists while m_mutex is already held.
 * @param username Username to look up in USERS.
 * @return Protocol::STATUS_OK if found, Protocol::STATUS_FAIL if absent, or Protocol::DB_ERROR.
 */
int SqliteDatabase::doesUserExistsLocked(const std::string& username)
{
    const char* sql = "SELECT 1 FROM USERS WHERE USERNAME = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return Protocol::DB_ERROR;
    }

    // Bind text parameter safely to eliminate SQL injection risk.
    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (stepRes == SQLITE_ROW)
    {
        return static_cast<int>(Protocol::STATUS_OK);
    }
    if (stepRes == SQLITE_DONE)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
    return Protocol::DB_ERROR;
}

/**
 * @brief Thread-safe check determining whether a username is registered.
 * @param username Username to look up.
 * @return Protocol::STATUS_OK if found, Protocol::STATUS_FAIL if absent, or Protocol::DB_ERROR.
 */
int SqliteDatabase::doesUserExists(const std::string& username)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return doesUserExistsLocked(username);
}

/**
 * @brief Thread-safe verification checking whether a username/password pair matches a DB record.
 * @param username Registered username.
 * @param password Candidate password.
 * @return Protocol::STATUS_OK on match, Protocol::STATUS_FAIL on mismatch, or Protocol::DB_ERROR.
 */
int SqliteDatabase::doesPasswordMatch(const std::string& username, const std::string& password)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql = "SELECT 1 FROM USERS WHERE USERNAME = ? AND PASSWORD = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return Protocol::DB_ERROR;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (stepRes == SQLITE_ROW)
    {
        return static_cast<int>(Protocol::STATUS_OK);
    }
    if (stepRes == SQLITE_DONE)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
    return Protocol::DB_ERROR;
}

/**
 * @brief Inserts a new user record into USERS using parameterized SQL bindings.
 * @param username Unique username.
 * @param password Validated user password.
 * @param email Validated email address.
 * @param address Optional residential address.
 * @param phone Optional phone number.
 * @param birthDate Optional birth date.
 * @return Protocol::STATUS_OK on successful insertion; Protocol::STATUS_FAIL if duplicate or DB error.
 */
int SqliteDatabase::addNewUser(
    const std::string& username,
    const std::string& password,
    const std::string& email,
    const std::string& address,
    const std::string& phone,
    const std::string& birthDate)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const int userExist = doesUserExistsLocked(username);
    if (userExist == Protocol::DB_ERROR || userExist == static_cast<int>(Protocol::STATUS_OK))
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    const char* sql =
        "INSERT INTO USERS (USERNAME, PASSWORD, EMAIL, ADDRESS, PHONE, BIRTH_DATE) "
        "VALUES (?, ?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, email.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, address.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, phone.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, birthDate.c_str(), -1, SQLITE_TRANSIENT);

    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return (stepRes == SQLITE_DONE)
        ? static_cast<int>(Protocol::STATUS_OK)
        : static_cast<int>(Protocol::STATUS_FAIL);
}

/**
 * @brief Selects up to @p num randomized multiple-choice trivia questions from QUESTIONS.
 * @param num Maximum number of questions to fetch.
 * @return List of Question objects with index 0 holding the canonical correct answer.
 */
std::list<Question> SqliteDatabase::getQuestions(int num)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::list<Question> questions;

    if (num <= 0)
    {
        return questions;
    }

    const char* sql =
        "SELECT QUESTION, CORRECT_ANS, ANS2, ANS3, ANS4 "
        "FROM QUESTIONS ORDER BY RANDOM() LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return questions;
    }

    sqlite3_bind_int(stmt, 1, num);

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        // Safely convert nullable SQLite UTF-8 column pointers to std::string.
        auto readCol = [stmt](int idx) -> std::string {
            const unsigned char* text = sqlite3_column_text(stmt, idx);
            return text ? reinterpret_cast<const char*>(text) : "";
        };

        std::string prompt = readCol(0);
        std::vector<std::string> answers = {
            readCol(1),
            readCol(2),
            readCol(3),
            readCol(4)
        };
        questions.emplace_back(std::move(prompt), std::move(answers));
    }

    sqlite3_finalize(stmt);
    return questions;
}

/**
 * @brief Inserts a custom user-submitted trivia question into QUESTIONS (v4.0.1 bonus).
 * @param question Question prompt text.
 * @param correctAnswer Correct answer text.
 * @param ans2 First wrong answer.
 * @param ans3 Second wrong answer.
 * @param ans4 Third wrong answer.
 * @return True if inserted cleanly; otherwise false.
 */
bool SqliteDatabase::addQuestion(
    const std::string& question,
    const std::string& correctAnswer,
    const std::string& ans2,
    const std::string& ans3,
    const std::string& ans4)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql =
        "INSERT INTO QUESTIONS (QUESTION, CORRECT_ANS, ANS2, ANS3, ANS4) "
        "VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    sqlite3_bind_text(stmt, 1, question.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, correctAnswer.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, ans2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, ans3.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, ans4.c_str(), -1, SQLITE_TRANSIENT);

    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return stepRes == SQLITE_DONE;
}

/**
 * @brief Records one completed match's performance metrics for a player into GAME_STATISTICS.
 * @param username Player username.
 * @param correctAnswers Correct answers achieved in the match.
 * @param totalAnswers Total questions attempted in the match.
 * @param avgAnswerTime Average answer latency in seconds.
 * @param score Computed match score.
 * @return True if inserted cleanly; otherwise false.
 */
bool SqliteDatabase::submitGameStatistics(
    const std::string& username,
    int correctAnswers,
    int totalAnswers,
    float avgAnswerTime,
    int score)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql =
        "INSERT INTO GAME_STATISTICS (USERNAME, CORRECT_ANSWERS, TOTAL_ANSWERS, AVG_ANSWER_TIME, SCORE) "
        "VALUES (?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, correctAnswers);
    sqlite3_bind_int(stmt, 3, totalAnswers);
    sqlite3_bind_double(stmt, 4, static_cast<double>(avgAnswerTime));
    sqlite3_bind_int(stmt, 5, score);

    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return stepRes == SQLITE_DONE;
}

/**
 * @brief Computes a player's mean answer time across all recorded games.
 * @param name Player username.
 * @return Mean answer time in seconds, or 0.0f if no games exist.
 */
float SqliteDatabase::getPlayerAverageAnswerTime(const std::string& name)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return querySingleFloatLocked(
        "SELECT COALESCE(AVG(AVG_ANSWER_TIME), 0.0) FROM GAME_STATISTICS WHERE USERNAME = ?;",
        name);
}

/**
 * @brief Sums all correct answers achieved by a player across all recorded games.
 * @param name Player username.
 * @return Cumulative correct answer count.
 */
int SqliteDatabase::getNumOfCorrectAnswers(const std::string& name)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return querySingleIntLocked(
        "SELECT COALESCE(SUM(CORRECT_ANSWERS), 0) FROM GAME_STATISTICS WHERE USERNAME = ?;",
        name);
}

/**
 * @brief Sums all attempted answers submitted by a player across all recorded games.
 * @param name Player username.
 * @return Cumulative total answer count.
 */
int SqliteDatabase::getNumOfTotalAnswers(const std::string& name)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return querySingleIntLocked(
        "SELECT COALESCE(SUM(TOTAL_ANSWERS), 0) FROM GAME_STATISTICS WHERE USERNAME = ?;",
        name);
}

/**
 * @brief Counts total completed matches recorded for a player.
 * @param name Player username.
 * @return Number of games played.
 */
int SqliteDatabase::getNumOfPlayerGames(const std::string& name)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return querySingleIntLocked(
        "SELECT COUNT(*) FROM GAME_STATISTICS WHERE USERNAME = ?;",
        name);
}

/**
 * @brief Sums a player's cumulative score across all recorded matches.
 * @param name Player username.
 * @return Total career score.
 */
int SqliteDatabase::getPlayerScore(const std::string& name)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return querySingleIntLocked(
        "SELECT COALESCE(SUM(SCORE), 0) FROM GAME_STATISTICS WHERE USERNAME = ?;",
        name);
}

/**
 * @brief Aggregates and ranks the top players globally by cumulative score.
 * @return Alternating vector of [username, scoreString, ...] limited to Protocol::TOP_HIGH_SCORES_LIMIT.
 */
std::vector<std::string> SqliteDatabase::getHighScore()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<std::string> scores;

    const char* sql =
        "SELECT USERNAME, SUM(SCORE) AS TOTAL_SCORE "
        "FROM GAME_STATISTICS "
        "GROUP BY USERNAME "
        "ORDER BY TOTAL_SCORE DESC "
        "LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return scores;
    }

    sqlite3_bind_int(stmt, 1, Protocol::TOP_HIGH_SCORES_LIMIT);

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        const unsigned char* usernameText = sqlite3_column_text(stmt, 0);
        const int totalScore = sqlite3_column_int(stmt, 1);

        scores.emplace_back(usernameText ? reinterpret_cast<const char*>(usernameText) : "");
        scores.emplace_back(std::to_string(totalScore));
    }

    sqlite3_finalize(stmt);
    return scores;
}

/**
 * @brief Upserts a named hex-encoded cryptographic key into CRYPTO_KEYS (v5.0.0 bonus).
 * @param keyName Unique key identifier.
 * @param keyHex Hexadecimal representation of the key bytes.
 * @return True if persisted successfully; otherwise false.
 */
bool SqliteDatabase::saveCryptoKey(const std::string& keyName, const std::string& keyHex)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql =
        "INSERT INTO CRYPTO_KEYS (KEY_NAME, KEY_HEX) VALUES (?, ?) "
        "ON CONFLICT(KEY_NAME) DO UPDATE SET KEY_HEX = excluded.KEY_HEX;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return false;
    }

    sqlite3_bind_text(stmt, 1, keyName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, keyHex.c_str(), -1, SQLITE_TRANSIENT);

    const int stepRes = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return stepRes == SQLITE_DONE;
}

/**
 * @brief Loads a named hex-encoded cryptographic key from CRYPTO_KEYS.
 * @param keyName Unique key identifier.
 * @return Stored hex string, or empty string if the key does not exist.
 */
std::string SqliteDatabase::loadCryptoKey(const std::string& keyName)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const char* sql = "SELECT KEY_HEX FROM CRYPTO_KEYS WHERE KEY_NAME = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    std::string keyHex;

    if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK)
    {
        return keyHex;
    }

    sqlite3_bind_text(stmt, 1, keyName.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        const unsigned char* text = sqlite3_column_text(stmt, 0);
        if (text != nullptr)
        {
            keyHex = reinterpret_cast<const char*>(text);
        }
    }

    sqlite3_finalize(stmt);
    return keyHex;
}

/**
 * @brief Executes a single-parameter SQL query and extracts column 0 as a float.
 *
 * Caller must hold m_mutex before invoking this helper.
 *
 * @param sql Parameterized SQL query with one text placeholder (?).
 * @param param String value bound to placeholder 1.
 * @return Floating-point result, or 0.0f on error/empty result.
 */
float SqliteDatabase::querySingleFloatLocked(const std::string& sql, const std::string& param)
{
    sqlite3_stmt* stmt = nullptr;
    float result = 0.0f;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
    {
        std::cerr << "SQLite prepare error: " << sqlite3_errmsg(m_db) << std::endl;
        return result;
    }

    sqlite3_bind_text(stmt, 1, param.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        result = static_cast<float>(sqlite3_column_double(stmt, 0));
    }

    sqlite3_finalize(stmt);
    return result;
}

/**
 * @brief Executes a single-parameter SQL query and extracts column 0 as an integer.
 *
 * Caller must hold m_mutex before invoking this helper.
 *
 * @param sql Parameterized SQL query with one text placeholder (?).
 * @param param String value bound to placeholder 1.
 * @return Integer result, or 0 on error/empty result.
 */
int SqliteDatabase::querySingleIntLocked(const std::string& sql, const std::string& param)
{
    sqlite3_stmt* stmt = nullptr;
    int result = 0;

    if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
    {
        std::cerr << "SQLite prepare error: " << sqlite3_errmsg(m_db) << std::endl;
        return result;
    }

    sqlite3_bind_text(stmt, 1, param.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        result = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return result;
}
