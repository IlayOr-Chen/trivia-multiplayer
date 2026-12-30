#include "LoginManager.h"
#include "InputValidator.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <iostream>

/**
 * @brief Constructs LoginManager backed by an abstract database interface.
 * @param database Non-owning pointer to an opened IDataBase instance.
 */
LoginManager::LoginManager(IDataBase* database)
    : m_database(database)
{
}

/**
 * @brief Clears all active in-memory user sessions safely on shutdown.
 */
LoginManager::~LoginManager()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_loggedUsers.clear();
}

/**
 * @brief Validates signup fields via regex and registers a new account in the database.
 * @param username Candidate username.
 * @param password Candidate password.
 * @param email Candidate email address.
 * @param address Optional residential address.
 * @param phone Optional phone number.
 * @param birthDate Optional birth date.
 * @param errorMsg Output string populated with a specific error message if registration fails.
 * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
 */
int LoginManager::signup(
    const std::string& username,
    const std::string& password,
    const std::string& email,
    const std::string& address,
    const std::string& phone,
    const std::string& birthDate,
    std::string& errorMsg)
{
    try
    {
        // Reject malformed fields before hitting the database lock.
        errorMsg = InputValidator::validateSignupFields(
            username, password, email, address, phone, birthDate);
        if (!errorMsg.empty())
        {
            return static_cast<int>(Protocol::STATUS_FAIL);
        }

        std::lock_guard<std::mutex> lock(m_mutex);
        const int addValue = m_database->addNewUser(
            username, password, email, address, phone, birthDate);

        if (addValue != static_cast<int>(Protocol::STATUS_OK))
        {
            errorMsg = "Username already exists or could not be registered.";
            return static_cast<int>(Protocol::STATUS_FAIL);
        }

        return static_cast<int>(Protocol::STATUS_OK);
    }
    catch (const std::exception& e)
    {
        errorMsg = "Internal error during signup.";
        std::cerr << "Exception during signup: " << e.what() << std::endl;
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
}

/**
 * @brief Verifies credentials against the database and opens a session if not already logged in.
 * @param username Candidate username.
 * @param password Candidate password.
 * @param socket Active client TCP socket handle.
 * @param errorMsg Output string populated with a descriptive failure reason on error.
 * @return Protocol::STATUS_OK on successful authentication; Protocol::STATUS_FAIL otherwise.
 */
int LoginManager::login(
    const std::string& username,
    const std::string& password,
    SOCKET socket,
    std::string& errorMsg)
{
    try
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Enforce single concurrent session per username across all connected clients.
        if (isUserLoggedInLocked(username))
        {
            errorMsg = "User is already logged in from another client.";
            return static_cast<int>(Protocol::STATUS_FAIL);
        }

        if (m_database->doesUserExists(username) != static_cast<int>(Protocol::STATUS_OK))
        {
            errorMsg = "Invalid username or password.";
            return static_cast<int>(Protocol::STATUS_FAIL);
        }

        if (m_database->doesPasswordMatch(username, password) != static_cast<int>(Protocol::STATUS_OK))
        {
            errorMsg = "Invalid username or password.";
            return static_cast<int>(Protocol::STATUS_FAIL);
        }

        m_loggedUsers.emplace_back(username, socket);
        return static_cast<int>(Protocol::STATUS_OK);
    }
    catch (const std::exception& e)
    {
        errorMsg = "Internal error during login.";
        std::cerr << "Exception during login: " << e.what() << std::endl;
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
}

/**
 * @brief Removes an authenticated user from the active session list by username.
 * @param username Username to log out.
 * @return Protocol::STATUS_OK if found and removed; Protocol::STATUS_FAIL otherwise.
 */
int LoginManager::logout(const std::string& username)
{
    try
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = std::find_if(m_loggedUsers.begin(), m_loggedUsers.end(),
            [&username](const LoggedUser& user) {
                return user.getUserName() == username;
            });

        if (it != m_loggedUsers.end())
        {
            m_loggedUsers.erase(it);
            return static_cast<int>(Protocol::STATUS_OK);
        }

        return static_cast<int>(Protocol::STATUS_FAIL);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during logout: " << e.what() << std::endl;
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
}

/**
 * @brief Removes whichever authenticated session belongs to a disconnecting client socket.
 * @param socket Disconnected client TCP socket handle.
 * @return Username of the logged-out session, or empty string if the socket was unauthenticated.
 */
std::string LoginManager::logoutBySocket(SOCKET socket)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = std::find_if(m_loggedUsers.begin(), m_loggedUsers.end(),
        [socket](const LoggedUser& user) {
            return user.getSocket() == socket;
        });

    if (it != m_loggedUsers.end())
    {
        std::string username = it->getUserName();
        m_loggedUsers.erase(it);
        return username;
    }

    return "";
}

/**
 * @brief Internal helper checking whether @p username already holds an active session.
 *
 * Caller must hold m_mutex before invoking this helper.
 *
 * @param username Username to check.
 * @return True if currently logged in; otherwise false.
 */
bool LoginManager::isUserLoggedInLocked(const std::string& username) const
{
    return std::any_of(m_loggedUsers.begin(), m_loggedUsers.end(),
        [&username](const LoggedUser& user) {
            return user.getUserName() == username;
        });
}
