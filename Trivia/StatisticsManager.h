#pragma once

#include <string>
#include <vector>
#include "IDatabase.h"

/**
 * @brief Business logic manager for querying player statistics and global high scores.
 */
class StatisticsManager
{
public:
    /**
     * @brief Constructs StatisticsManager backed by an abstract database interface.
     * @param database Non-owning pointer to an IDataBase implementation.
     */
    explicit StatisticsManager(IDataBase* database);

    ~StatisticsManager() = default;

    /**
     * @brief Retrieves formatted personal statistics for a specific user.
     *
     * Returned vector order:
     * [0] averageAnswerTime, [1] correctAnswers, [2] totalAnswers, [3] gamesPlayed, [4] totalScore.
     *
     * @param username Player username.
     * @return Vector of formatted statistic strings.
     */
    std::vector<std::string> getUserStatistics(const std::string& username);

    /**
     * @brief Retrieves the top-ranked players and their cumulative scores.
     * @return Alternating vector of [username, scoreString, ...] up to Protocol::TOP_HIGH_SCORES_LIMIT.
     */
    std::vector<std::string> getHighScore();

private:
    IDataBase* m_database;
};
