#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include "ProtocolConstants.h"

/**
 * @brief Represents a multiple-choice trivia question and its candidate answers.
 *
 * By convention, index 0 (Protocol::CORRECT_ANSWER_INDEX) in m_possibleAnswers
 * holds the canonical correct answer before answers are shuffled for clients.
 */
class Question
{
public:
    /**
     * @brief Default constructor producing an empty question placeholder.
     */
    Question() = default;

    /**
     * @brief Constructs a trivia question with its prompt and answer list.
     * @param question The question prompt text.
     * @param possibleAnswers Vector of 4 answers with the correct answer at index 0.
     */
    Question(std::string question, std::vector<std::string> possibleAnswers)
        : m_question(std::move(question)), m_possibleAnswers(std::move(possibleAnswers))
    {
    }

    /**
     * @brief Returns the question prompt text.
     * @return The question string.
     */
    const std::string& getQuestion() const
    {
        return m_question;
    }

    /**
     * @brief Returns all candidate answers for this question.
     * @return Vector of possible answer strings.
     */
    const std::vector<std::string>& getPossibleAnswers() const
    {
        return m_possibleAnswers;
    }

    /**
     * @brief Returns the canonical correct answer text.
     * @return The correct answer string at Protocol::CORRECT_ANSWER_INDEX.
     * @throws std::out_of_range If no answers are stored.
     */
    const std::string& getCorrectAnswer() const
    {
        if (m_possibleAnswers.empty())
        {
            throw std::out_of_range("Question contains no possible answers.");
        }
        return m_possibleAnswers[Protocol::CORRECT_ANSWER_INDEX];
    }

private:
    std::string m_question;
    std::vector<std::string> m_possibleAnswers;
};
