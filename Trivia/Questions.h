#pragma once

#include <iostream>
#include <vector>

#define CORRECT_ANS 0

class Question
{

public:

	Question(std::string question, std::vector<std::string> possibleAnswers) : m_question(question), m_possibleAnswers(possibleAnswers)
	{
	}

	std::string getQuestion()
	{
		return m_question;
	}
	std::vector<std::string> getPossibleAnswers()
	{
		return m_possibleAnswers;
	}
	std::string getCorrectAnswer()
	{
		return m_possibleAnswers[CORRECT_ANS];
	}

private:
	std::string m_question;
	std::vector<std::string> m_possibleAnswers;
};