#pragma once

#include <WinSock2.h>
#include <mutex>
#include <string>
#include <vector>
#include "IDatabase.h"

/**
 * Represents an authenticated user session bound to an active client socket.
 */
class LoggedUser
{
public:
    /**
     * Constructs a LoggedUser value object.
     *
     * @param username Authenticated player username.
     * @param socket Active client TCP socket handle.
     */
    LoggedUser(std::string username, SOCKET socket)
        : m_username(std::move(username)), m_socket(socket)
    {
    }

    /**
     * Returns the user's username.
     *
     * @return Constant reference to the username string.
     */
    const std::string& getUserName() const { return m_username; }

    /**
     * Returns the TCP socket associated with this session.
     *
     * @return Client socket handle.
     */
    SOCKET getSocket() const { return m_socket; }

    /**
     * Compares two LoggedUser instances by username.
     *
     * @param other Another LoggedUser to compare against.
     * @return True if usernames are equal.
     */
    bool operator==(const LoggedUser& other) const
    {
        return m_username == other.m_username;
    }

    /**
     * Compares two LoggedUser instances for inequality by username.
     *
     * @param other Another LoggedUser to compare against.
     * @return True if usernames differ.
     */
    bool operator!=(const LoggedUser& other) const
    {
        return !(*this == other);
    }

    /**
     * Ordering operator enabling LoggedUser to serve as a std::map key.
     *
     * @param other Another LoggedUser to compare against.
     * @return True if this username lexicographically precedes other's username.
     */
    bool operator<(const LoggedUser& other) const
    {
        return m_username < other.m_username;
    }

private:
    std::string m_username;
    SOCKET m_socket;
};

/**
 * Thread-safe manager handling user registration, authentication, and active sessions.
 */
class LoginManager
{
public:
    /**
     * Constructs LoginManager using an abstract database interface.
     *
     * @param database Non-owning pointer to an opened IDataBase implementation.
     */
    explicit LoginManager(IDataBase* database);

    /**
     * Clears all in-memory logged-in session records on shutdown.
     */
    ~LoginManager();

    /**
     * Validates and registers a new user in the database.
     *
     * @param username Candidate username.
     * @param password Candidate password.
     * @param email Candidate email address.
     * @param address Optional residential address.
     * @param phone Optional phone number.
     * @param birthDate Optional birth date.
     * @param errorMsg Output parameter populated with a descriptive reason on failure.
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    int signup(
        const std::string& username,
        const std::string& password,
        const std::string& email,
        const std::string& address,
        const std::string& phone,
        const std::string& birthDate,
        std::string& errorMsg);

    /**
     * Authenticates a user and prevents duplicate concurrent logins.
     *
     * @param username Username to log in.
     * @param password Password to verify.
     * @param socket Active client socket handle.
     * @param errorMsg Output parameter populated with a descriptive reason on failure.
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    int login(
        const std::string& username,
        const std::string& password,
        SOCKET socket,
        std::string& errorMsg);

    /**
     * Logs out an active user by username.
     *
     * @param username Username to remove from the logged-in list.
     * @return Protocol::STATUS_OK if found and removed; Protocol::STATUS_FAIL otherwise.
     */
    int logout(const std::string& username);

    /**
     * Logs out any active session associated with a disconnected client socket.
     *
     * @param socket Disconnected client socket handle.
     * @return Username that was logged out, or empty string if socket had no active session.
     */
    std::string logoutBySocket(SOCKET socket);

private:
    bool isUserLoggedInLocked(const std::string& username) const;

    IDataBase* m_database;
    std::vector<LoggedUser> m_loggedUsers;
    mutable std::mutex m_mutex;
};
