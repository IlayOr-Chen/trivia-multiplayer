#include "GameRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs a GameRequestHandler bound to a player and their active Game session.
 * @param factory Reference to the RequestHandlerFactory.
 * @param user Participating player session.
 * @param game Shared pointer to the live Game instance.
 * @param gameManager Reference to the shared GameManager.
 */
GameRequestHandler::GameRequestHandler(
    RequestHandlerFactory& factory,
    LoggedUser user,
    std::shared_ptr<Game> game,
    GameManager& gameManager)
    : m_handlerFactory(factory),
      m_gameManager(gameManager),
      m_game(std::move(game)),
      m_user(std::move(user))
{
}

/**
 * @brief Checks whether the incoming request is a valid in-game command.
 * @param req Incoming parsed request envelope.
 * @return True for GET_QUESTION, SUBMIT_ANSWER, GET_GAME_RESULTS, or LEAVE_GAME; otherwise false.
 */
bool GameRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::GET_QUESTION ||
           req.id == RequestId::SUBMIT_ANSWER ||
           req.id == RequestId::GET_GAME_RESULTS ||
           req.id == RequestId::LEAVE_GAME;
}

/**
 * @brief Routes a validated in-game request to the corresponding handler method.
 * @param req Incoming request envelope.
 * @param socket Active client TCP socket handle.
 * @return RequestResult containing the serialized response and next state handler.
 */
RequestResult GameRequestHandler::handleRequest(const RequestInfo& req, SOCKET /*socket*/)
{
    switch (req.id)
    {
    case RequestId::GET_QUESTION:
        return getQuestion(req);
    case RequestId::SUBMIT_ANSWER:
        return submitAnswer(req);
    case RequestId::GET_GAME_RESULTS:
        return getGameResults(req);
    case RequestId::LEAVE_GAME:
        return leaveGame(req);
    default:
        return createErrorResult("Request is not relevant to GameRequestHandler.");
    }
}

/**
 * @brief Fetches the player's next unanswered trivia question and shuffled answer map.
 * @param reqInfo Incoming GET_QUESTION request envelope.
 * @return GetQuestionResponse with status=1 and question/answers, or status=0 if none remain.
 */
RequestResult GameRequestHandler::getQuestion(const RequestInfo& /*reqInfo*/)
{
    GetQuestionResponse res;
    std::string questionText;
    std::map<unsigned int, std::string> answers;

    if (m_game && m_game->getQuestionForUser(m_user, questionText, answers))
    {
        res.status = Protocol::STATUS_OK;
        res.question = std::move(questionText);
        res.answers = std::move(answers);
    }
    else
    {
        // Status 0 signals to the client that all questions for this match have been answered.
        res.status = Protocol::STATUS_FAIL;
    }

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetQuestionResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Evaluates the player's answer choice and returns the correct answer ID for UI feedback.
 * @param reqInfo Incoming SUBMIT_ANSWER request containing answerId (1..4 or 0 for timeout).
 * @return SubmitAnswerResponse containing status and correctAnswerId.
 */
RequestResult GameRequestHandler::submitAnswer(const RequestInfo& reqInfo)
{
    const SubmitAnswerRequest req = JsonRequestPacketDeserializer::deserializeSubmitAnswerRequest(reqInfo.buffer);

    unsigned int correctAnswerId = 0;
    const bool accepted = m_game && m_game->submitAnswer(m_user, req.answerId, correctAnswerId);

    SubmitAnswerResponse res;
    res.status = accepted ? Protocol::STATUS_OK : Protocol::STATUS_FAIL;
    res.correctAnswerId = correctAnswerId;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeSubmitAnswerResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Returns ranked final match results once all participants finish, or status=0 while waiting.
 *
 * When the final player retrieves results, the room and game entries are reclaimed automatically.
 *
 * @param reqInfo Incoming GET_GAME_RESULTS request envelope.
 * @return GetGameResultsResponse paired with MenuRequestHandler (if finished) or `this` (if waiting).
 */
RequestResult GameRequestHandler::getGameResults(const RequestInfo& /*reqInfo*/)
{
    GetGameResultsResponse res;
    RequestResult reqResult;

    if (m_game && m_game->areAllPlayersFinished())
    {
        res.status = Protocol::STATUS_OK;
        res.results = m_game->getGameResults(m_handlerFactory.getDatabase());

        // Release room membership and clean up the match once the last participant has collected results.
        m_handlerFactory.getRoomManager().removeUserFromRoom(m_game->getGameId(), m_user);
        if (m_handlerFactory.getRoomManager().getRoomLoggedUsers(m_game->getGameId()).empty())
        {
            m_handlerFactory.getRoomManager().deleteRoom(m_game->getGameId());
            m_gameManager.deleteGame(m_game->getGameId());
        }

        reqResult.response = JsonResponsePacketSerializer::serializeGetGameResultsResponse(res);
        reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
        return reqResult;
    }

    // Other players are still answering; return status=0 and stay in GameRequestHandler for next poll.
    res.status = Protocol::STATUS_FAIL;
    reqResult.response = JsonResponsePacketSerializer::serializeGetGameResultsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Removes a player leaving mid-game, persists their partial stats, and returns to Menu.
 * @param reqInfo Incoming LEAVE_GAME request envelope.
 * @return LeaveGameResponse paired with MenuRequestHandler.
 */
RequestResult GameRequestHandler::leaveGame(const RequestInfo& /*reqInfo*/)
{
    if (m_game)
    {
        m_game->removePlayer(m_user, m_handlerFactory.getDatabase());
        m_handlerFactory.getRoomManager().removeUserFromRoom(m_game->getGameId(), m_user);

        if (!m_game->hasActivePlayers())
        {
            m_handlerFactory.getRoomManager().deleteRoom(m_game->getGameId());
            m_gameManager.deleteGame(m_game->getGameId());
        }
    }

    LeaveGameResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeLeaveGameResponse(res);
    reqResult.newHandler = m_handlerFactory.createMenuRequestHandler(m_user);
    return reqResult;
}

/**
 * @brief Helper building an ErrorResponse while keeping the client in GameRequestHandler.
 * @param msg Descriptive error message.
 * @return RequestResult containing the serialized error and `this`.
 */
RequestResult GameRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
