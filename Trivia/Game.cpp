#include "Game.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <cmath>
#include <random>

/**
 * @brief Initializes a multiplayer Game session with shared questions and per-player tracking state.
 * @param gameId Unique game identifier (matches the originating room ID).
 * @param questions Ordered vector of trivia questions shared across all participants.
 * @param players List of players entering the match.
 * @param answerTimeout Maximum seconds allowed per question.
 */
Game::Game(
    unsigned int gameId,
    std::vector<Question> questions,
    const std::vector<LoggedUser>& players,
    unsigned int answerTimeout)
    : m_gameId(gameId),
      m_answerTimeout(answerTimeout),
      m_questions(std::move(questions))
{
    for (const LoggedUser& player : players)
    {
        GameData data;
        data.hasFinished = m_questions.empty();
        m_players.emplace(player, data);
    }
}

/**
 * @brief Issues the player's next trivia question with randomly shuffled answer choices (IDs 1..4).
 *
 * Records the steady_clock start timestamp on first issue so server-side latency measurement
 * cannot be forged by the client.
 *
 * @param user Requesting player.
 * @param outQuestion Output parameter populated with the question text.
 * @param outAnswers Output map of shuffled answer IDs (1..4) to answer text.
 * @return True if a question was returned; false if the player completed all questions.
 */
bool Game::getQuestionForUser(
    const LoggedUser& user,
    std::string& outQuestion,
    std::map<unsigned int, std::string>& outAnswers)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_players.find(user);
    if (it == m_players.end())
    {
        return false;
    }

    GameData& data = it->second;
    if (data.currentQuestionIndex >= m_questions.size())
    {
        data.hasFinished = true;
        return false;
    }

    const Question& currentQuestion = m_questions[data.currentQuestionIndex];
    outQuestion = currentQuestion.getQuestion();

    // Only shuffle and start the timer once per question; duplicate polls reuse the same mapping.
    if (!data.questionIssued)
    {
        std::vector<std::string> answers = currentQuestion.getPossibleAnswers();
        const std::string correctText = currentQuestion.getCorrectAnswer();

        // Shuffle answer choices with a thread-local Mersenne Twister seeded from hardware entropy.
        thread_local std::mt19937 rng(std::random_device{}());
        std::shuffle(answers.begin(), answers.end(), rng);

        data.currentShuffledAnswers.clear();
        data.currentCorrectAnswerId = 0;

        for (size_t i = 0; i < answers.size(); ++i)
        {
            const unsigned int answerId = static_cast<unsigned int>(i + 1);
            data.currentShuffledAnswers[answerId] = answers[i];
            if (answers[i] == correctText)
            {
                data.currentCorrectAnswerId = answerId;
            }
        }

        data.questionStartTime = std::chrono::steady_clock::now();
        data.questionIssued = true;
    }

    outAnswers = data.currentShuffledAnswers;
    return true;
}

/**
 * @brief Evaluates a submitted answer, updates running accuracy and average answer time, and advances.
 * @param user Submitting player.
 * @param answerId Selected answer ID (1..4), or Protocol::TIMEOUT_ANSWER_ID (0) if timed out.
 * @param outCorrectAnswerId Output parameter set to the correct answer ID for UI feedback.
 * @return True if accepted and recorded; false if the player had no active pending question.
 */
bool Game::submitAnswer(
    const LoggedUser& user,
    unsigned int answerId,
    unsigned int& outCorrectAnswerId)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_players.find(user);
    if (it == m_players.end())
    {
        return false;
    }

    GameData& data = it->second;
    if (data.hasFinished || !data.questionIssued || data.currentQuestionIndex >= m_questions.size())
    {
        return false;
    }

    // Clamp elapsed answer time to [0, m_answerTimeout] seconds to handle minor network jitter.
    const auto now = std::chrono::steady_clock::now();
    double elapsedSec = std::chrono::duration<double>(now - data.questionStartTime).count();
    if (elapsedSec < 0.0)
    {
        elapsedSec = 0.0;
    }
    if (m_answerTimeout > 0 && elapsedSec > static_cast<double>(m_answerTimeout))
    {
        elapsedSec = static_cast<double>(m_answerTimeout);
    }

    outCorrectAnswerId = data.currentCorrectAnswerId;

    // Answer ID 0 represents client timeout and is always counted as incorrect.
    if (answerId != Protocol::TIMEOUT_ANSWER_ID && answerId == data.currentCorrectAnswerId)
    {
        data.correctAnswerCount++;
    }
    else
    {
        data.wrongAnswerCount++;
    }

    data.totalAnswerTimeSec += elapsedSec;
    const unsigned int totalAnswered = data.correctAnswerCount + data.wrongAnswerCount;
    data.averageAnswerTime = (totalAnswered > 0)
        ? static_cast<float>(data.totalAnswerTimeSec / static_cast<double>(totalAnswered))
        : 0.0f;

    data.currentQuestionIndex++;
    data.questionIssued = false;
    data.currentShuffledAnswers.clear();

    if (data.currentQuestionIndex >= m_questions.size())
    {
        data.hasFinished = true;
    }

    return true;
}

/**
 * @brief Marks a player as departed while keeping their partial score visible in final results.
 * @param user Departing or disconnecting player.
 * @param db Database interface used to persist partial match stats immediately.
 */
void Game::removePlayer(const LoggedUser& user, IDataBase* db)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_players.find(user);
    if (it != m_players.end())
    {
        // Mark finished so remaining peers are never deadlocked waiting on a departed player.
        it->second.hasLeft = true;
        it->second.hasFinished = true;
        persistPlayerStatsLocked(it->first.getUserName(), it->second, db);
    }
}

/**
 * @brief Checks whether every participant has finished all questions or left the match.
 * @return True if all players are done; false if any player is still answering.
 */
bool Game::areAllPlayersFinished() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& entry : m_players)
    {
        if (!entry.second.hasFinished)
        {
            return false;
        }
    }
    return true;
}

/**
 * @brief Persists any unpersisted player statistics to SQLite and returns the ranked leaderboard.
 * @param db Database interface used to store completed game stats.
 * @return Vector of PlayerResults sorted descending by score (tie-break: lower average answer time).
 */
std::vector<PlayerResults> Game::getGameResults(IDataBase* db)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<PlayerResults> results;
    results.reserve(m_players.size());

    for (auto& entry : m_players)
    {
        const std::string& username = entry.first.getUserName();
        GameData& data = entry.second;

        persistPlayerStatsLocked(username, data, db);

        PlayerResults row;
        row.username = username;
        row.correctAnswerCount = data.correctAnswerCount;
        row.wrongAnswerCount = data.wrongAnswerCount;
        row.averageAnswerTime = data.averageAnswerTime;
        row.score = calculateScore(data.correctAnswerCount, data.averageAnswerTime);
        results.push_back(std::move(row));
    }

    // Rank highest score first; break equal scores by faster average response time.
    std::sort(results.begin(), results.end(), [](const PlayerResults& a, const PlayerResults& b) {
        if (a.score != b.score)
        {
            return a.score > b.score;
        }
        return a.averageAnswerTime < b.averageAnswerTime;
    });

    return results;
}

/**
 * @brief Checks whether at least one participant has not explicitly left the game.
 * @return True if active participants remain; false if all players have departed.
 */
bool Game::hasActivePlayers() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& entry : m_players)
    {
        if (!entry.second.hasLeft)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Computes a player's numeric match score rewarding accuracy and fast answers.
 *
 * Formula: max(1, correctAnswers * 100 - round(avgAnswerTime * 5)), or 0 when correctAnswers == 0.
 *
 * @param correctAnswers Number of correct answers in the match.
 * @param avgAnswerTime Average seconds spent per question.
 * @return Non-negative integer match score.
 */
int Game::calculateScore(unsigned int correctAnswers, float avgAnswerTime)
{
    if (correctAnswers == 0)
    {
        return 0;
    }

    const int rawScore =
        static_cast<int>(correctAnswers) * Protocol::POINTS_PER_CORRECT_ANSWER -
        static_cast<int>(std::round(avgAnswerTime * Protocol::TIME_PENALTY_FACTOR));

    return (rawScore > 0) ? rawScore : 1;
}

/**
 * @brief Persists a single player's match stats to SQLite exactly once (idempotent under polling).
 *
 * Caller must hold m_mutex before invoking this helper.
 *
 * @param username Player username.
 * @param data Player's match state (updated with statsPersisted = true).
 * @param db Database interface pointer.
 */
void Game::persistPlayerStatsLocked(const std::string& username, GameData& data, IDataBase* db)
{
    if (data.statsPersisted || db == nullptr)
    {
        return;
    }

    const int totalAnswers = static_cast<int>(data.correctAnswerCount + data.wrongAnswerCount);
    const int score = calculateScore(data.correctAnswerCount, data.averageAnswerTime);

    db->submitGameStatistics(
        username,
        static_cast<int>(data.correctAnswerCount),
        totalAnswers,
        data.averageAnswerTime,
        score);

    data.statsPersisted = true;
}
