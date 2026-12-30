#pragma once

#include <memory>
#include <string>
#include "Game.h"
#include "GameManager.h"
#include "IRequestHandler.h"
#include "LoginManager.h"

class RequestHandlerFactory;

/**
 * Request handler governing an active player's state during a live trivia match (v4.0.0).
 *
 * Handles GET_QUESTION, SUBMIT_ANSWER, GET_GAME_RESULTS, and LEAVE_GAME requests.
 */
class GameRequestHandler : public IRequestHandler
{
public:
    /**
     * Constructs a GameRequestHandler for a player participating in `game`.
     *
     * @param factory Reference to the handler factory.
     * @param user Participating player.
     * @param game Shared pointer to the active Game session.
     * @param gameManager Reference to the shared GameManager.
     */
    GameRequestHandler(
        RequestHandlerFactory& factory,
        LoggedUser user,
        std::shared_ptr<Game> game,
        GameManager& gameManager);

    bool isRequestRelevant(const RequestInfo& req) override;
    RequestResult handleRequest(const RequestInfo& req, SOCKET socket) override;

private:
    /** Issues the next trivia question and 4 shuffled answers to the player. */
    RequestResult getQuestion(const RequestInfo& reqInfo);

    /** Evaluates a submitted answer and returns the correct answer ID. */
    RequestResult submitAnswer(const RequestInfo& reqInfo);

    /** Returns final ranked game results once all participants finish. */
    RequestResult getGameResults(const RequestInfo& reqInfo);

    /** Removes the player from the active game and room, transitioning back to Menu. */
    RequestResult leaveGame(const RequestInfo& reqInfo);

    /** Creates an ErrorResponse keeping the client in GameRequestHandler. */
    RequestResult createErrorResult(const std::string& msg);

    RequestHandlerFactory& m_handlerFactory;
    GameManager& m_gameManager;
    std::shared_ptr<Game> m_game;
    LoggedUser m_user;
};
