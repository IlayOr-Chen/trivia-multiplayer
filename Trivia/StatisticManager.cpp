#include "StatisticsManager.h"

StatisticsManager::StatisticsManager(IDataBase* database)
    : m_database(database)
{
}

std::vector<std::string> StatisticsManager::getUserStatistics(const std::string& username)
{
    std::vector<std::string> statistics;
    statistics.push_back(std::to_string(m_database->getPlayerAverageAnswerTime(username)));
    statistics.push_back(std::to_string(m_database->getNumOfCorrectAnswers(username)));
    statistics.push_back(std::to_string(m_database->getNumOfTotalAnswers(username)));
    statistics.push_back(std::to_string(m_database->getNumOfPlayerGames(username)));
    statistics.push_back(std::to_string(m_database->getPlayerScore(username)));
    return statistics;
}

std::vector<std::string> StatisticsManager::getHighScore()
{
    return m_database->getHighScore();
}
