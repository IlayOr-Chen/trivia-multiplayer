#pragma once
#include <iostream>
#include <io.h>
#include "sqlite3.h"
#include <string>

#define OK 1
#define FAIL 0
#define DB_ERROR -1

int userExistsCallback(void* data, int argc, char** argv, char** azColName);
int checkQuestionsCallback(void* data, int argc, char** argv, char** azColName);


class IDataBase {

public:
    virtual bool open() = 0;
    virtual bool close() = 0;

    virtual int doesUserExists(const std::string& username) = 0;
    virtual int doesPasswordMatch(const std::string& username, const std::string& password) = 0;
    virtual int addNewUser(const std::string& username, const std::string& password, const std::string& email) = 0;

};



class SqliteDatabase : public IDataBase {

public:
    virtual bool open() override;
    virtual bool close() override;

    virtual int doesUserExists(const std::string& username) override;
    virtual int doesPasswordMatch(const std::string& username, const std::string& password) override;
    virtual int addNewUser(const std::string& username, const std::string& password, const std::string& email) override;

private:
    sqlite3* db;

};