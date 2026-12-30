#include "LoginManager.h"
#include "InputValidator.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <iostream>

LoginManager::LoginManager(IDataBase* database)
    : m_database(database)
{
}

LoginManager::~LoginManager()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_loggedUsers.clear();
}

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

int LoginManager::login(
    const std::string& username,
    const std::string& password,
    SOCKET socket,
    std::string& errorMsg)
{
    try
    {
        std::lock_guard<std::mutex> lock(m_mutex);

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

bool LoginManager::isUserLoggedInLocked(const std::string& username) const
{
    return std::any_of(m_loggedUsers.begin(), m_loggedUsers.end(),
        [&username](const LoggedUser& user) {
            return user.getUserName() == username;
        });
}
