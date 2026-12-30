#include "MenuRequestHandler.h"
#include "JsonRequestPacketDeserializer.h"
#include "JsonResponsePacketSerializer.h"
#include "ProtocolConstants.h"
#include "RequestHandlerFactory.h"

/**
 * @brief Constructs a MenuRequestHandler bound to an authenticated user session.
 * @param factory Reference to the RequestHandlerFactory.
 * @param user Authenticated user currently navigating the main menu.
 */
MenuRequestHandler::MenuRequestHandler(RequestHandlerFactory& factory, LoggedUser user)
    : m_handlerFactory(factory), m_user(std::move(user))
{
}

/**
 * @brief Checks whether the incoming request opcode is permitted from the main menu state.
 * @param req Incoming parsed request envelope.
 * @return True if req.id is a supported menu/lobby/stats/bonus request; otherwise false.
 */
bool MenuRequestHandler::isRequestRelevant(const RequestInfo& req)
{
    return req.id == RequestId::LOGOUT ||
           req.id == RequestId::CREATE_ROOM ||
           req.id == RequestId::JOIN_ROOM ||
           req.id == RequestId::GET_ROOMS ||
           req.id == RequestId::GET_PLAYERS_IN_ROOM ||
           req.id == RequestId::GET_PERSONAL_STATS ||
           req.id == RequestId::GET_HIGH_SCORE ||
           req.id == RequestId::ADD_QUESTION ||
           req.id == RequestId::JOIN_HEAD_TO_HEAD;
}

/**
 * @brief Routes a validated menu request to its corresponding action method.
 * @param req Incoming request envelope.
 * @param socket Active client TCP socket handle (unused here as m_user already holds it).
 * @return RequestResult containing the serialized response and next state handler.
 */
RequestResult MenuRequestHandler::handleRequest(const RequestInfo& req, SOCKET /*socket*/)
{
    switch (req.id)
    {
    case RequestId::LOGOUT:
        return logout(req);
    case RequestId::GET_ROOMS:
        return getRooms(req);
    case RequestId::GET_PLAYERS_IN_ROOM:
        return getPlayersInRoom(req);
    case RequestId::GET_PERSONAL_STATS:
        return getPersonalStats(req);
    case RequestId::GET_HIGH_SCORE:
        return getHighScore(req);
    case RequestId::JOIN_ROOM:
        return joinRoom(req);
    case RequestId::CREATE_ROOM:
        return createRoom(req);
    case RequestId::ADD_QUESTION:
        return addQuestion(req);
    case RequestId::JOIN_HEAD_TO_HEAD:
        return joinHeadToHead(req);
    default:
        return createErrorResult("Request is not relevant to MenuRequestHandler.");
    }
}

/**
 * @brief Logs out the current user and transitions the client back to LoginRequestHandler.
 * @param reqInfo Incoming LOGOUT request envelope.
 * @return LogoutResponse + LoginRequestHandler on success, or ErrorResponse on failure.
 */
RequestResult MenuRequestHandler::logout(const RequestInfo& /*reqInfo*/)
{
    const int code = m_handlerFactory.getLoginManager().logout(m_user.getUserName());
    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        return createErrorResult("Logout failed.");
    }

    LogoutResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeLogoutResponse(res);
    reqResult.newHandler = m_handlerFactory.createLoginRequestHandler();
    return reqResult;
}

/**
 * @brief Retrieves all open public rooms and keeps the client in MenuRequestHandler.
 * @param reqInfo Incoming GET_ROOMS request envelope.
 * @return GetRoomsResponse containing metadata for all joinable public rooms.
 */
RequestResult MenuRequestHandler::getRooms(const RequestInfo& /*reqInfo*/)
{
    GetRoomsResponse res;
    res.status = Protocol::STATUS_OK;
    res.rooms = m_handlerFactory.getRoomManager().getRooms();

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetRoomsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Fetches the list of player usernames inside a requested room ID.
 * @param reqInfo Incoming GET_PLAYERS_IN_ROOM request containing roomId.
 * @return GetPlayersInRoomResponse or ErrorResponse if the room no longer exists.
 */
RequestResult MenuRequestHandler::getPlayersInRoom(const RequestInfo& reqInfo)
{
    const GetPlayersInRoomRequest req = JsonRequestPacketDeserializer::deserializeGetPlayersRequest(reqInfo.buffer);
    RoomData meta;
    std::vector<std::string> players;

    if (!m_handlerFactory.getRoomManager().getRoomSnapshot(req.roomId, meta, players))
    {
        return createErrorResult("Requested room does not exist.");
    }

    GetPlayersInRoomResponse res;
    res.status = Protocol::STATUS_OK;
    res.players = std::move(players);

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetPlayersInRoomResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Fetches career gameplay statistics for the currently authenticated user.
 * @param reqInfo Incoming GET_PERSONAL_STATS request envelope.
 * @return GetPersonalStatsResponse containing formatted statistics strings.
 */
RequestResult MenuRequestHandler::getPersonalStats(const RequestInfo& /*reqInfo*/)
{
    GetPersonalStatsResponse res;
    res.status = Protocol::STATUS_OK;
    res.statistics = m_handlerFactory.getStatisticsManager().getUserStatistics(m_user.getUserName());

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetPersonalStatsResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Fetches the global top-5 leaderboard from StatisticsManager.
 * @param reqInfo Incoming GET_HIGH_SCORE request envelope.
 * @return GetHighScoreResponse containing alternating [username, score] entries.
 */
RequestResult MenuRequestHandler::getHighScore(const RequestInfo& /*reqInfo*/)
{
    GetHighScoreResponse res;
    res.status = Protocol::STATUS_OK;
    res.statistics = m_handlerFactory.getStatisticsManager().getHighScore();

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeGetHighScoreResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Joins an existing room and transitions the client to RoomMemberRequestHandler.
 * @param reqInfo Incoming JOIN_ROOM request containing target roomId.
 * @return JoinRoomResponse + RoomMemberRequestHandler on success, or ErrorResponse if full/closed.
 */
RequestResult MenuRequestHandler::joinRoom(const RequestInfo& reqInfo)
{
    const JoinRoomRequest req = JsonRequestPacketDeserializer::deserializeJoinRoomRequest(reqInfo.buffer);
    const int code = m_handlerFactory.getRoomManager().addUserToRoom(req.roomId, m_user);

    if (code != static_cast<int>(Protocol::STATUS_OK))
    {
        return createErrorResult("Unable to join room (room may be full, active, or closed).");
    }

    JoinRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeJoinRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createRoomMemberRequestHandler(m_user, req.roomId);
    return reqResult;
}

/**
 * @brief Creates a new public trivia room and transitions the creator to RoomAdminRequestHandler.
 * @param reqInfo Incoming CREATE_ROOM request containing room settings.
 * @return CreateRoomResponse + RoomAdminRequestHandler on success, or ErrorResponse on invalid bounds.
 */
RequestResult MenuRequestHandler::createRoom(const RequestInfo& reqInfo)
{
    const CreateRoomRequest req = JsonRequestPacketDeserializer::deserializeCreateRoomRequest(reqInfo.buffer);

    RoomData roomData;
    roomData.name = req.roomName;
    roomData.maxPlayers = req.maxUsers;
    roomData.numOfQuestionsInGame = req.questionCount;
    roomData.timePerQuestion = req.answerTimeout;
    roomData.isActive = false;

    const unsigned int roomId = m_handlerFactory.getRoomManager().createRoom(m_user, roomData);
    if (roomId == Protocol::INVALID_ROOM_ID)
    {
        return createErrorResult("Invalid room configuration (check player count, question count, and timeout bounds).");
    }

    CreateRoomResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeCreateRoomResponse(res);
    reqResult.newHandler = m_handlerFactory.createRoomAdminRequestHandler(m_user, roomId);
    return reqResult;
}

/**
 * @brief Validates and inserts a user-contributed question into the SQLite database (v4.0.1 bonus).
 * @param reqInfo Incoming ADD_QUESTION request containing prompt, correct answer, and 3 wrong answers.
 * @return AddQuestionResponse on success, or ErrorResponse if fields are empty or DB write fails.
 */
RequestResult MenuRequestHandler::addQuestion(const RequestInfo& reqInfo)
{
    const AddQuestionRequest req = JsonRequestPacketDeserializer::deserializeAddQuestionRequest(reqInfo.buffer);

    if (req.question.empty() || req.correctAnswer.empty() ||
        req.wrongAnswer1.empty() || req.wrongAnswer2.empty() || req.wrongAnswer3.empty())
    {
        return createErrorResult("All question and answer fields must be non-empty.");
    }

    const bool inserted = m_handlerFactory.getDatabase()->addQuestion(
        req.question,
        req.correctAnswer,
        req.wrongAnswer1,
        req.wrongAnswer2,
        req.wrongAnswer3);

    if (!inserted)
    {
        return createErrorResult("Failed to save question to database.");
    }

    AddQuestionResponse res;
    res.status = Protocol::STATUS_OK;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeAddQuestionResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}

/**
 * @brief Enters 1v1 Head-to-Head matchmaking and assigns RoomAdmin or RoomMember role (v4.0.1 bonus).
 * @param reqInfo Incoming JOIN_HEAD_TO_HEAD request envelope.
 * @return JoinHeadToHeadResponse paired with RoomAdmin (first player) or RoomMember (matched second player).
 */
RequestResult MenuRequestHandler::joinHeadToHead(const RequestInfo& /*reqInfo*/)
{
    bool isAdmin = false;
    const unsigned int roomId = m_handlerFactory.getRoomManager().joinOrCreateHeadToHeadRoom(m_user, isAdmin);
    if (roomId == Protocol::INVALID_ROOM_ID)
    {
        return createErrorResult("Unable to enter Head-to-Head matchmaking.");
    }

    JoinHeadToHeadResponse res;
    res.status = Protocol::STATUS_OK;
    res.roomId = roomId;
    res.isAdmin = isAdmin;
    res.isMatched = !isAdmin;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeJoinHeadToHeadResponse(res);
    // First player hosts the 1v1 room and triggers StartGame after countdown; second player joins as member.
    reqResult.newHandler = isAdmin
        ? static_cast<IRequestHandler*>(m_handlerFactory.createRoomAdminRequestHandler(m_user, roomId))
        : static_cast<IRequestHandler*>(m_handlerFactory.createRoomMemberRequestHandler(m_user, roomId));
    return reqResult;
}

/**
 * @brief Helper building an ErrorResponse while preserving MenuRequestHandler as the active state.
 * @param msg Descriptive error message for the client.
 * @return RequestResult containing the serialized error and `this`.
 */
RequestResult MenuRequestHandler::createErrorResult(const std::string& msg)
{
    ErrorResponse res;
    res.message = msg;

    RequestResult reqResult;
    reqResult.response = JsonResponsePacketSerializer::serializeErrorResponse(res);
    reqResult.newHandler = this;
    return reqResult;
}
