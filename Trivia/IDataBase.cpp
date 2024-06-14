#include "IDataBase.h"

int existsCallback(void* data, int argc, char** argv, char** azColName)
{
    *static_cast<int*>(data) = (argc != 0) ? OK : FAIL;
    return 0;
}

int getHighScoreCallback(void* data, int argc, char** argv, char** azColName)
{
    const int UNAME_INX = 0, SCORE_INX = 1;

    if (argc == 2)
    {
        static_cast<std::vector<std::string>*>(data)->push_back(argv[UNAME_INX]);
        static_cast<std::vector<std::string>*>(data)->push_back(argv[SCORE_INX]);
    }

    return 0;
}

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

		std::string questionsCreateQuery = "CREATE TABLE IF NOT EXISTS QUESTIONS(QID INTEGER PRIMARY KEY ,QUESTION TEXT NOT NULL,CORRECT_ANS TEXT NOT NULL,ANS2 TEXT NOT NULL, ANS3 TEXT NOT NULL, ANS4 TEXT NOT NULL);";
		res = sqlite3_exec(this->db, questionsCreateQuery.c_str(), nullptr, nullptr, nullptr);

		std::string statisticCreateQuery = "CREATE TABLE IF NOT EXISTS STATISTIC(GAMEID INTEGER PRIMARY KEY,UNAME TEXT NOT NULL,ISCORRECT INTEGER,ANSWERTIME INTEGER NOT NULL,SCORE INTEGER NOT NULL, FOREIGN KEY(UNAME) REFERENCES USERS(UNAME), FOREIGN KEY(GAMEID) REFERENCES GAMES(GAMEID));";
		res = sqlite3_exec(this->db, statisticCreateQuery.c_str(), nullptr, nullptr, nullptr);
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
	int res = sqlite3_exec(db, userGetQuery.c_str(), existsCallback, &ans, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR doesUserExist" << std::endl;
		ans = DB_ERROR;
	}
	return ans;
}

int SqliteDatabase::doesPasswordMatch(const std::string& username, const std::string& password)
{
	int ans = FAIL;
	
	std::string checkPasswordQuery = "SELECT * FROM USERS WHERE USERNAME = \"" + username + "\" AND PASSWORD = \"" + password + "\";";
	int res = sqlite3_exec(db, checkPasswordQuery.c_str(), existsCallback, &ans, nullptr);
	if (res != SQLITE_OK)
	{
		std::cerr << "ERROR doesPasswordMatch" << std::endl;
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

void SqliteDatabase::insertQuestion(sqlite3* db, int questionID, const std::string& question, const std::string& correctAnswer, const std::string& question1, const std::string& question2, const std::string& question3)
{
    std::string sql = "INSERT INTO QUESTIONS (QID, QUESTION, CORRECT_ANS, ANS2, ANS3, ANS4) VALUES (?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_int(stmt, 1, questionID);
    sqlite3_bind_text(stmt, 2, question.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, correctAnswer.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, question1.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, question2.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, question3.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::cerr << "Failed to execute statement: " << sqlite3_errmsg(db) << std::endl;
    }

    sqlite3_finalize(stmt);
}


std::list<Question> SqliteDatabase::getQuestions(int num)
{
    return std::list<Question>();
}

float SqliteDatabase::getPlayerAverageAnswerTime(std::string name)
{
    float time = 0;
    std::string statement = "SELECT AVG(ANSWERTIME) FROM STATISTIC\ WHERE UNAME = \"" + name + "\";";
    time = getFloatResult(this->db, statement);
    return time;
}

int SqliteDatabase::getNumOfCorrectAnswers(std::string name)
{
    int num = 0;
    std::string statement = "SELECT COUNT(UNAME) FROM STATISTIC\ WHERE UNAME = \"" + name + "\" AND ISCORRECT = 1;";
    num = getIntResult(this->db, statement);
    return num;
}

int SqliteDatabase::getNumOfTotalAnswers(std::string name)
{
    int num = 0;
    std::string statement = "SELECT COUNT(UNAME) FROM STATISTIC\ WHERE UNAME = \"" + name + "\";";
    num = getIntResult(this->db, statement);
    return num;
}

int SqliteDatabase::getNumOfPlayerGames(std::string name)
{
    int num = 0;
    std::string statement = "SELECT COUNT(DISTINCT GAMEID) FROM STATISTIC WHERE UNAME = \"" + name + "\";";
    num = getIntResult(this->db, statement);
    return num;
}

int SqliteDatabase::getPlayerScore(std::string name)
{
    int score = 0;
    std::string statement = "SELECT SCORE FROM STATISTIC\ WHERE UNAME = \"" + name + "\";";
    score = getIntResult(this->db, statement);
    return score;
}

std::vector<std::string> SqliteDatabase::getHighScore()
{
    std::vector<std::string> scores;
    std::string statement = "SELECT UNAME, SCORE FROM STATISTIC ORDER BY SCORE DESC LIMIT 3;";
    std::cout << "test";
    int res = sqlite3_exec(db, statement.c_str(), getHighScoreCallback, &scores, nullptr);
    std::cout << res;
    if (res != SQLITE_OK)
    {
        return std::vector<std::string>();
    }

    return scores;
}




float SqliteDatabase::getFloatResult(sqlite3* db, const std::string& sql)
{
    sqlite3_stmt* stmt;
    float result = 0.0;

    // Prepare the SQL statement
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        return result;
    }

    // Execute the statement and retrieve the result
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        // Assuming the result is in the first column and is of type float
        result = static_cast<float>(sqlite3_column_double(stmt, 0));
    }


    // Finalize the statement to release resources
    sqlite3_finalize(stmt);

    return result;
}

int SqliteDatabase::getIntResult(sqlite3* db, const std::string& sql)
{
    sqlite3_stmt* stmt;
    int result = 0;

    // Prepare the SQL statement
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << std::endl;
        return result;
    }

    // Execute the statement and retrieve the result
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        // Assuming the result is in the first column and is of type int
        result = sqlite3_column_int(stmt, 0);
    }
    else {
        std::cerr << "Failed to retrieve data: " << sqlite3_errmsg(db) << std::endl;
    }

    // Finalize the statement to release resources
    sqlite3_finalize(stmt);

    return result;
}
