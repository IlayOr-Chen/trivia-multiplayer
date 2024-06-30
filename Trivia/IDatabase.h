#pragma once
#include <iostream>
#include <io.h>
#include "sqlite3.h"
#include <string>
#include <vector>
#include <list>
#include "Questions.h"

#define OK 1
#define FAIL 0
#define DB_ERROR -1

int existsCallback(void* data, int argc, char** argv, char** azColName);
int getHighScoreCallback(void* data, int argc, char** argv, char** azColName);


class IDataBase {

public:
    virtual bool open() = 0;
    virtual bool close() = 0;

    virtual int doesUserExists(const std::string& username) = 0;
    virtual int doesPasswordMatch(const std::string& username, const std::string& password) = 0;
    virtual int addNewUser(const std::string& username, const std::string& password, const std::string& email) = 0;
    
    virtual std::list<Question> getQuestions(int num) = 0;
    virtual float getPlayerAverageAnswerTime(std::string name) = 0;
    virtual int getNumOfCorrectAnswers(std::string name) = 0;
    virtual int getNumOfTotalAnswers(std::string name) = 0;
    virtual int getNumOfPlayerGames(std::string name) = 0;
    virtual int getPlayerScore(std::string name) = 0;
    virtual std::vector<std::string> getHighScore() = 0;
};



class SqliteDatabase : public IDataBase {

public:
    virtual bool open() override;
    virtual bool close() override;

    virtual int doesUserExists(const std::string& username) override;
    virtual int doesPasswordMatch(const std::string& username, const std::string& password) override;
    virtual int addNewUser(const std::string& username, const std::string& password, const std::string& email) override;
    
    std::list<Question> getQuestions(int num)override;
    float getPlayerAverageAnswerTime(std::string name) override;
    int getNumOfCorrectAnswers(std::string name) override;
    int getNumOfTotalAnswers(std::string name) override;
    int getNumOfPlayerGames(std::string name) override;
    int getPlayerScore(std::string name) override;
    std::vector<std::string> getHighScore() override;

    float getFloatResult(sqlite3* db, const std::string& sql);
    int getIntResult(sqlite3* db, const std::string& sql);

private:
    void insertQuestion(sqlite3* db, int questionID, const std::string& question, const std::string& correctAnswer,
        const std::string& question1, const std::string& question2, const std::string& question3);

    sqlite3* db;

};