#include "LoginManager.h"

#define OK 1
#define FAIL 0

LoginManager::LoginManager(IDataBase* database) : m_database(database) {}

LoginManager::~LoginManager()
{
	this->m_loggedUsers.clear();
}


int LoginManager::signup(std::string username, std::string password, std::string email)
{
	try {
		int addValue = m_database->addNewUser(username, password, email);

		if (addValue == FAIL)
		{
			std::cerr << "Problem with adding new user";
			return FAIL;
		}
		return OK;
	} 
	catch (const std::exception& e) 
	{
		std::cerr << "Exception during signup: " << e.what() << std::endl;
		return FAIL;
	}
}

int LoginManager::login(std::string username, std::string password, SOCKET socket)
{
	try {
		if (m_database->doesUserExists(username)) 
		{
			if (m_database->doesPasswordMatch(username, password)) 
			{
				LoggedUser user(username, socket);
				m_loggedUsers.push_back(user);
				return OK;
			}
		}
		return FAIL;
	}
	catch (const std::exception& e) {
		std::cerr << "Exception during login: " << e.what() << std::endl;
		return FAIL;
	}
}

int LoginManager::logout(std::string username)
{
	try 
	{
		for (auto it = m_loggedUsers.begin(); it != this->m_loggedUsers.end(); ++it) // search the user in the vector of users
		{
			if (it->getUserName() == username)
			{
				m_loggedUsers.erase(it);
				return OK;
			}
		}
		return FAIL;
	}
	catch (const std::exception& e)
	{
		std::cerr << "Exception during logout: " << e.what() << std::endl;
		return FAIL;
	}
}
