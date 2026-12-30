#include "GameManager.h"

GameManager::GameManager(IDataBase* database)
    : m_database(database)
{
}

std::shared_ptr<Game> GameManager::createGame(
    unsigned int roomId,
    const std::vector<LoggedUser>& players,
    unsigned int questionCount,
    unsigned int answerTimeout)
{
    std::list<Question> dbQuestions = m_database->getQuestions(static_cast<int>(questionCount));
    std::vector<Question> questions(dbQuestions.begin(), dbQuestions.end());

    auto game = std::make_shared<Game>(roomId, std::move(questions), players, answerTimeout);

    std::lock_guard<std::mutex> lock(m_mutex);
    m_games[roomId] = game;
    return game;
}

std::shared_ptr<Game> GameManager::getGame(unsigned int gameId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_games.find(gameId);
    return (it != m_games.end()) ? it->second : nullptr;
}

void GameManager::deleteGame(unsigned int gameId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_games.erase(gameId);
}

void GameManager::removePlayerFromAllGames(const std::string& username)
{
    std::vector<std::shared_ptr<Game>> snapshot;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (const auto& entry : m_games)
        {
            snapshot.push_back(entry.second);
        }
    }

    LoggedUser dummy(username, INVALID_SOCKET);
    for (const auto& game : snapshot)
    {
        game->removePlayer(dummy, m_database);
    }
}
