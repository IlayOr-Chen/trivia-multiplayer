#include "StatisticsManager.h"

/**
 * @brief Constructs StatisticsManager backed by an abstract database interface.
 * @param database Non-owning pointer to an opened IDataBase instance.
 */
StatisticsManager::StatisticsManager(IDataBase* database)
    : m_database(database)
{
}

/**
 * @brief Queries and formats all career statistics for a given player.
 * @param username Target player's username.
 * @return Vector containing [avgAnswerTime, correctAnswers, totalAnswers, gamesPlayed, totalScore].
 */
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

/**
 * @brief Fetches the top global players ranked by cumulative score from the database.
 * @return Alternating vector of [username, scoreString, ...] up to Protocol::TOP_HIGH_SCORES_LIMIT.
 */
std::vector<std::string> StatisticsManager::getHighScore()
{
    return m_database->getHighScore();
}
