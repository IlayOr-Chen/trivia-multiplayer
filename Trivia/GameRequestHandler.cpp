#include "GameRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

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

bool GameRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::GET_QUESTION ||
           req.id == RequestId::SUBMIT_ANSWER ||
           req.id == RequestId::GET_GAME_RESULTS ||
           req.id == RequestId::LEAVE_GAME;
}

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
        // Status 0 signals that the player has answered all questions in this match.
        res.status = Protocol::STATUS_FAIL;
    }

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetQuestionResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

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

RequestResult GameRequestHandler::getGameResults(const RequestInfo& /*reqInfo*/)
{
    GetGameResultsResponse res;
    RequestResult reqResult;

    if (m_game && m_game->areAllPlayersFinished())
    {
        res.status = Protocol::STATUS_OK;
        res.results = m_game->getGameResults(m_handlerFactory.getDatabase());

        // Clean up room membership now that the match has concluded for this player.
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

    // Match is still in progress for other players; return status 0 and remain in GameRequestHandler.
    res.status = Protocol::STATUS_FAIL;
    reqResult.response = JsonResponsePacketSerializer::serializeGetGameResultsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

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

RequestResult GameRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
