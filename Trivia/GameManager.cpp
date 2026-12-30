#include "GameManager.h"

/**
 * @brief Constructs GameManager backed by an abstract database interface.
 * @param database Non-owning pointer to an opened IDataBase instance.
 */
GameManager::GameManager(IDataBase* database)
    : m_database(database)
{
}

/**
 * @brief Loads random questions from SQLite and registers a new Game instance keyed by roomId.
 * @param roomId Originating room ID (reused as the game ID for fast lookup by room members).
 * @param players Snapshot of participating players.
 * @param questionCount Number of trivia questions to fetch.
 * @param answerTimeout Time limit per question in seconds.
 * @return Shared pointer to the newly created Game session.
 */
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

/**
 * @brief Retrieves a shared pointer to an active Game session by ID.
 * @param gameId Game/room identifier.
 * @return Shared pointer to the Game, or nullptr if not found.
 */
std::shared_ptr<Game> GameManager::getGame(unsigned int gameId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_games.find(gameId);
    return (it != m_games.end()) ? it->second : nullptr;
}

/**
 * @brief Removes a concluded game from the active game map.
 * @param gameId Identifier of the game to erase.
 */
void GameManager::deleteGame(unsigned int gameId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_games.erase(gameId);
}

/**
 * @brief Marks a disconnected user as having left every active game so peers can finish cleanly.
 * @param username Username of the disconnecting player.
 */
void GameManager::removePlayerFromAllGames(const std::string& username)
{
    // Copy game handles under lock first to avoid nested locking (GameManager -> Game).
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
