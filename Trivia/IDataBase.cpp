#include "IDataBase.h"

bool SqliteDatabase::open()
{
    const char* DB_NAME = "Trivia.db";
    int fileExist = _access(DB_NAME, 0);

    int res = sqlite3_open(DB_NAME, &this->db);

    if (res != SQLITE_OK)
    {
        this->db = nullptr;
        std::cout << "SQL FAIL" << std::endl;
        return false;
    }

    if (fileExist != 0)
    {
        std::string usersCreateQuery = "CREATE TABLE USERS (USERNAME TEXT PRIMARY KEY NOT NULL, PASSWORD TEXT NOT NULL, EMAIL TEXT NOT NULL);";
        res = sqlite3_exec(this->db, usersCreateQuery.c_str(), nullptr, nullptr, nullptr);
    }
    return true;
}

bool SqliteDatabase::close()
{
    if (this->db)
    {
        sqlite3_close(this->db);
        this->db = nullptr;
        return true;
    }

    return false;
}

int SqliteDatabase::doesUserExists(const std::string& username)
{
	int ans = FAIL;

	std::string userGetQuery = "SELECT * FROM USERS WHERE USERNAME = \"" + username + "\";";
	int res = sqlite3_exec(db, userGetQuery.c_str(), userExistsCallback, &ans, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR SQL - Getting user" << std::endl;
		ans = DB_ERROR;
	}
	return ans;
}

int SqliteDatabase::doesPasswordMatch(const std::string& username, const std::string& password)
{
	int ans = FAIL;
	
	std::string checkPasswordQuery = "SELECT * FROM USERS WHERE USERNAME = \"" + username + "\" AND PASSWORD = \"" + password + "\";";
	int res = sqlite3_exec(db, checkPasswordQuery.c_str(), userExistsCallback, &ans, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR SQL - Getting user" << std::endl;
		ans = DB_ERROR;
	}
	return ans;
}

int SqliteDatabase::addNewUser(const std::string& username, const std::string& password, const std::string& email)
{
	int userExist = doesUserExists(username);

	if (userExist == DB_ERROR || userExist == OK)
	{
		return FAIL;
	}

	std::string createQuery = "INSERT INTO USERS VALUES(\"" + username + "\", \"" + password + "\", \"" + email + "\");";
	int res = sqlite3_exec(db, createQuery.c_str(), nullptr, nullptr, nullptr);
	if (res != SQLITE_OK)
	{
		return FAIL;
	}

	return OK;
}

int userExistsCallback(void* data, int argc, char** argv, char** azColName)
{
	*static_cast<int*>(data) = (argc != 0) ? OK : FAIL;
	return 0;
}

int checkQuestionsCallback(void* data, int argc, char** argv, char** azColName)
{
	//Check if there are questions in db to know if to add them or not
	*static_cast<int*>(data) = (argv[0][0] != '0') ? OK : FAIL;
	return 0;
}