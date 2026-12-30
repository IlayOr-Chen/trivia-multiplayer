#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "Game.h"
#include "IDatabase.h"
#include "RoomManager.h"

/**
 * @brief Thread-safe manager creating, tracking, and retiring active multiplayer Game sessions.
 */
class GameManager
{
public:
    /**
     * @brief Constructs GameManager backed by an abstract database interface.
     * @param database Non-owning pointer to an opened IDataBase instance.
     */
    explicit GameManager(IDataBase* database);

    ~GameManager() = default;

    /**
     * @brief Creates a new Game instance from a room's player list and question settings.
     * @param roomId Identifier of the room starting gameplay (also used as the game ID).
     * @param players Snapshot of players in the room.
     * @param questionCount Number of random trivia questions to load from the DB.
     * @param answerTimeout Time limit per question in seconds.
     * @return Shared pointer to the newly created Game instance.
     */
    std::shared_ptr<Game> createGame(
        unsigned int roomId,
        const std::vector<LoggedUser>& players,
        unsigned int questionCount,
        unsigned int answerTimeout);

    /**
     * @brief Retrieves an existing active Game by its ID.
     * @param gameId Game/room identifier.
     * @return Shared pointer to the Game, or nullptr if not found.
     */
    std::shared_ptr<Game> getGame(unsigned int gameId) const;

    /**
     * @brief Deletes a finished game from memory.
     * @param gameId Identifier of the game to remove.
     */
    void deleteGame(unsigned int gameId);

    /**
     * @brief Marks a disconnected user as having left any active games so peers are not blocked.
     * @param username Username of the disconnecting player.
     */
    void removePlayerFromAllGames(const std::string& username);

private:
    IDataBase* m_database;
    std::map<unsigned int, std::shared_ptr<Game>> m_games;
    mutable std::mutex m_mutex;
};
