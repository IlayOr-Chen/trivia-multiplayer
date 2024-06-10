#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "IDataBase.h"

class LoggedUser
{
public:
	LoggedUser(std::string username) : m_username(username) {}
	std::string getUserName() const { return m_username; }

	// In the logout method, std::find uses the overloaded == operator to find the LoggedUser object in the m_loggedUsers vector.
	bool operator==(const LoggedUser& other) const
    {
        return m_username == other.m_username;
    }
	
private:
	std::string m_username;	
};


class LoginManager
{
public:
	LoginManager(IDataBase* database);
	~LoginManager();

	int signup(std::string username, std::string password, std::string email);
	int login(std::string username, std::string password);
	int logout(std::string username);
private:
	IDataBase* m_database;
	std::vector<LoggedUser> m_loggedUsers;
};
