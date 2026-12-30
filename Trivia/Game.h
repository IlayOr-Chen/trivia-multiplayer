#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "IDatabase.h"
#include "LoginManager.h"
#include "Questions.h"

/**
 * @brief Per-player runtime state tracked during an active trivia match.
 */
struct GameData
{
    size_t currentQuestionIndex = 0;
    std::map<unsigned int, std::string> currentShuffledAnswers;
    unsigned int currentCorrectAnswerId = 0;
    std::chrono::steady_clock::time_point questionStartTime;
    bool questionIssued = false;

    unsigned int correctAnswerCount = 0;
    unsigned int wrongAnswerCount = 0;
    double totalAnswerTimeSec = 0.0;
    float averageAnswerTime = 0.0f;
    bool hasFinished = false;
    bool hasLeft = false;
    bool statsPersisted = false;
};

/**
 * @brief Final summary row returned for each participant at the end of a game.
 */
struct PlayerResults
{
    std::string username;
    unsigned int correctAnswerCount = 0;
    unsigned int wrongAnswerCount = 0;
    float averageAnswerTime = 0.0f;
    int score = 0;
};

/**
 * @brief Thread-safe engine representing one active multiplayer trivia game session.
 *
 * Ensures all players receive the same set of questions, shuffles answer choices per
 * question, tracks timing/accuracy, handles mid-game departures without blocking others,
 * and computes ranked final results.
 */
class Game
{
public:
    /**
     * @brief Constructs a new Game session for the given players and question set.
     * @param gameId Unique game identifier (matches the originating room ID).
     * @param questions Ordered vector of trivia questions shared by all players.
     * @param players Participants starting the game.
     * @param answerTimeout Maximum allowed seconds per question.
     */
    Game(
        unsigned int gameId,
        std::vector<Question> questions,
        const std::vector<LoggedUser>& players,
        unsigned int answerTimeout);

    /**
     * @brief Retrieves the next unanswered question and shuffled answer map (IDs 1..4) for a player.
     * @param user Requesting player.
     * @param outQuestion Output prompt text of the next question.
     * @param outAnswers Output map of answerId (1..4) to answer text.
     * @return True if a question was issued; false if the player has completed all questions.
     */
    bool getQuestionForUser(
        const LoggedUser& user,
        std::string& outQuestion,
        std::map<unsigned int, std::string>& outAnswers);

    /**
     * @brief Evaluates a player's submitted answer and updates their score/timing statistics.
     * @param user Submitting player.
     * @param answerId Chosen answer ID (1..4), or Protocol::TIMEOUT_ANSWER_ID (0) on timeout.
     * @param outCorrectAnswerId Output parameter set to the correct answer ID (1..4).
     * @return True if the answer was processed; false if player had no active question.
     */
    bool submitAnswer(
        const LoggedUser& user,
        unsigned int answerId,
        unsigned int& outCorrectAnswerId);

    /**
     * @brief Marks a player as having left the game while retaining their stats for the leaderboard.
     * @param user Departing player.
     * @param db Database interface used to persist partial stats immediately.
     */
    void removePlayer(const LoggedUser& user, IDataBase* db);

    /**
     * @brief Checks whether every player in the game has finished or left.
     * @return True if all players are done; false if at least one player is still playing.
     */
    bool areAllPlayersFinished() const;

    /**
     * @brief Persists any unpersisted player statistics to SQLite and returns sorted results.
     * @param db Database interface used for persistence.
     * @return Vector of PlayerResults sorted descending by score (tie-break: lower average time).
     */
    std::vector<PlayerResults> getGameResults(IDataBase* db);

    /**
     * @brief Checks whether any player has not yet left or finished viewing the game.
     * @return True if active players remain; otherwise false.
     */
    bool hasActivePlayers() const;

    /**
     * @brief Returns this game's unique identifier.
     * @return Game ID.
     */
    unsigned int getGameId() const { return m_gameId; }

    /**
     * @brief Calculates a player's numeric game score from correct answers and answer speed.
     * @param correctAnswers Number of correct answers.
     * @param avgAnswerTime Average seconds spent per question.
     * @return Non-negative integer score.
     */
    static int calculateScore(unsigned int correctAnswers, float avgAnswerTime);

private:
    void persistPlayerStatsLocked(const std::string& username, GameData& data, IDataBase* db);

    unsigned int m_gameId;
    unsigned int m_answerTimeout;
    std::vector<Question> m_questions;
    std::map<LoggedUser, GameData> m_players;
    mutable std::mutex m_mutex;
};
