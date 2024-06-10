#pragma once

#include "IDataBase.h"
#include <vector>

class StatisticsManager
{
public:
	StatisticsManager(IDataBase* database);
	~StatisticsManager() = default;

	std::vector<std::string> getUserStatistics(std::string username);
	std::vector<std::string> getHighScore();

private:
	IDataBase* m_database;

};
