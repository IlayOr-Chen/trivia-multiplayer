#include "Game.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <cmath>
#include <random>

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

    // If re-requested before submission, return the same shuffled ordering.
    if (!data.questionIssued)
    {
        std::vector<std::string> answers = currentQuestion.getPossibleAnswers();
        const std::string correctText = currentQuestion.getCorrectAnswer();

        // Shuffle candidate answers using a thread-local Mersenne Twister seeded from hardware entropy.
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

    // Answer ID 0 represents client timeout and is always evaluated as incorrect.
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

void Game::removePlayer(const LoggedUser& user, IDataBase* db)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_players.find(user);
    if (it != m_players.end())
    {
        it->second.hasLeft = true;
        it->second.hasFinished = true;
        persistPlayerStatsLocked(it->first.getUserName(), it->second, db);
    }
}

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

    // Rank highest score first; break ties by faster average answer time.
    std::sort(results.begin(), results.end(), [](const PlayerResults& a, const PlayerResults& b) {
        if (a.score != b.score)
        {
            return a.score > b.score;
        }
        return a.averageAnswerTime < b.averageAnswerTime;
    });

    return results;
}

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
