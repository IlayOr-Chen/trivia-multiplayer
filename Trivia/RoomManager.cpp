#include "RoomManager.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

/**
 * @brief Constructs a Room initialized with its configuration metadata and creator as first member.
 * @param roomData Room configuration metadata.
 * @param admin User who created the room.
 */
Room::Room(const RoomData& roomData, const LoggedUser& admin)
    : m_metadata(roomData)
{
    m_users.push_back(admin);
}

/**
 * @brief Releases the room's in-memory member list on destruction.
 */
Room::~Room()
{
    m_users.clear();
}

/**
 * @brief Adds a player to this room if it is not active, not at capacity, and not already joined.
 * @param user Player attempting to join.
 * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL if rejected.
 */
int Room::addUser(const LoggedUser& user)
{
    // Disallow late joins once gameplay has started.
    if (m_metadata.isActive)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    // Enforce the room's configured maximum player capacity.
    if (m_users.size() >= m_metadata.maxPlayers)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    // Prevent the same user from occupying two slots in the same room.
    if (std::find(m_users.begin(), m_users.end(), user) != m_users.end())
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    m_users.push_back(user);
    return static_cast<int>(Protocol::STATUS_OK);
}

/**
 * @brief Removes a player from this room's member vector.
 * @param user Player to remove.
 * @return Protocol::STATUS_OK if found and removed; Protocol::STATUS_FAIL otherwise.
 */
int Room::removeUser(const LoggedUser& user)
{
    auto it = std::find(m_users.begin(), m_users.end(), user);
    if (it != m_users.end())
    {
        m_users.erase(it);
        return static_cast<int>(Protocol::STATUS_OK);
    }
    return static_cast<int>(Protocol::STATUS_FAIL);
}

/**
 * @brief Collects the usernames of all players currently waiting or playing in this room.
 * @return Vector of username strings.
 */
std::vector<std::string> Room::getAllUsers() const
{
    std::vector<std::string> usernames;
    usernames.reserve(m_users.size());
    for (const LoggedUser& user : m_users)
    {
        usernames.push_back(user.getUserName());
    }
    return usernames;
}

/**
 * @brief Validates room parameters, assigns a unique room ID, and inserts the room into m_rooms.
 * @param admin User creating the room.
 * @param roomData Requested room configuration (name, maxPlayers, questionCount, timePerQuestion).
 * @return Newly allocated positive room ID on success; Protocol::INVALID_ROOM_ID on invalid input.
 */
unsigned int RoomManager::createRoom(const LoggedUser& admin, RoomData roomData)
{
    if (roomData.name.empty() ||
        roomData.maxPlayers < Protocol::MIN_ROOM_PLAYERS ||
        roomData.maxPlayers > Protocol::MAX_ROOM_PLAYERS ||
        roomData.numOfQuestionsInGame < Protocol::MIN_QUESTIONS_PER_GAME ||
        roomData.numOfQuestionsInGame > Protocol::MAX_QUESTIONS_PER_GAME ||
        roomData.timePerQuestion < Protocol::MIN_ANSWER_TIMEOUT_SEC ||
        roomData.timePerQuestion > Protocol::MAX_ANSWER_TIMEOUT_SEC)
    {
        return Protocol::INVALID_ROOM_ID;
    }

    std::lock_guard<std::mutex> lock(m_mutex);
    roomData.id = m_nextRoomId++;
    roomData.isActive = false;

    m_rooms.emplace(roomData.id, Room(roomData, admin));
    return roomData.id;
}

/**
 * @brief Deletes a room from the active room map by ID.
 * @param roomId Identifier of the room to remove.
 * @return Protocol::STATUS_OK if found and deleted; Protocol::STATUS_FAIL otherwise.
 */
int RoomManager::deleteRoom(unsigned int roomId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it != m_rooms.end())
    {
        m_rooms.erase(it);
        return static_cast<int>(Protocol::STATUS_OK);
    }
    return static_cast<int>(Protocol::STATUS_FAIL);
}

/**
 * @brief Checks whether a room with the specified ID exists.
 * @param roomId Room identifier.
 * @return True if present in m_rooms; otherwise false.
 */
bool RoomManager::hasRoom(unsigned int roomId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_rooms.find(roomId) != m_rooms.end();
}

/**
 * @brief Returns whether the room has transitioned into an active game.
 * @param roomId Room identifier.
 * @return Protocol::STATUS_OK (1) if active; Protocol::STATUS_FAIL (0) if waiting or missing.
 */
unsigned int RoomManager::getRoomState(unsigned int roomId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return Protocol::STATUS_FAIL;
    }
    return it->second.isActive() ? Protocol::STATUS_OK : Protocol::STATUS_FAIL;
}

/**
 * @brief Lists metadata snapshots for all open public lobby rooms.
 * @return Vector of RoomData entries excluding active games and 1v1 matchmaking rooms.
 */
std::vector<RoomData> RoomManager::getRooms() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<RoomData> rooms;
    rooms.reserve(m_rooms.size());

    for (const auto& entry : m_rooms)
    {
        const RoomData meta = entry.second.getMetadataStats();
        // Exclude dedicated 1v1 matchmaking rooms and already-started matches from public browse list.
        if (!meta.isHeadToHead && !meta.isActive)
        {
            rooms.push_back(meta);
        }
    }

    return rooms;
}

/**
 * @brief Returns a mutable reference to an existing room or throws if absent.
 * @param roomId Room identifier.
 * @return Reference to the Room object.
 * @throws std::out_of_range If no room matches @p roomId.
 */
Room& RoomManager::getRoom(unsigned int roomId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        throw std::out_of_range("Room ID not found: " + std::to_string(roomId));
    }
    return it->second;
}

/**
 * @brief Thread-safely adds a player to an existing room.
 * @param roomId Target room identifier.
 * @param user Player attempting to join.
 * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL if room missing, full, or active.
 */
int RoomManager::addUserToRoom(unsigned int roomId, const LoggedUser& user)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
    return it->second.addUser(user);
}

/**
 * @brief Thread-safely removes a player from a specific room.
 * @param roomId Target room identifier.
 * @param user Player to remove.
 * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL if room or player not found.
 */
int RoomManager::removeUserFromRoom(unsigned int roomId, const LoggedUser& user)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }
    return it->second.removeUser(user);
}

/**
 * @brief Removes a disconnecting player from all rooms and prunes any room left empty.
 * @param username Disconnecting player's username.
 */
void RoomManager::removeUserFromAllRooms(const std::string& username)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    LoggedUser dummy(username, INVALID_SOCKET);

    for (auto it = m_rooms.begin(); it != m_rooms.end(); )
    {
        it->second.removeUser(dummy);
        if (it->second.getAllUsers().empty())
        {
            it = m_rooms.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

/**
 * @brief Atomically copies a room's metadata and member usernames under lock.
 * @param roomId Target room identifier.
 * @param outMetadata Output parameter receiving the RoomData snapshot.
 * @param outPlayers Output parameter receiving the player username vector.
 * @return True if the room exists; false if it was closed or never existed.
 */
bool RoomManager::getRoomSnapshot(
    unsigned int roomId,
    RoomData& outMetadata,
    std::vector<std::string>& outPlayers) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return false;
    }

    outMetadata = it->second.getMetadataStats();
    outPlayers = it->second.getAllUsers();
    return true;
}

/**
 * @brief Returns a thread-safe copy of all LoggedUser objects inside a room.
 * @param roomId Target room identifier.
 * @return Vector of LoggedUser members, or empty vector if room does not exist.
 */
std::vector<LoggedUser> RoomManager::getRoomLoggedUsers(unsigned int roomId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return {};
    }
    return it->second.getLoggedUsers();
}

/**
 * @brief Updates a room's active (in-game) flag under lock.
 * @param roomId Target room identifier.
 * @param active True to mark the match started; false otherwise.
 * @return True if the room was found and updated; otherwise false.
 */
bool RoomManager::setRoomActive(unsigned int roomId, bool active)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rooms.find(roomId);
    if (it == m_rooms.end())
    {
        return false;
    }
    it->second.setActive(active);
    return true;
}

/**
 * @brief Pairs a player into an open 1v1 Head-to-Head room or creates a new waiting room (v4.0.1 bonus).
 * @param user Player requesting 1v1 matchmaking.
 * @param outIsAdmin Output flag set to true if the player created a new room (waits as host),
 *                   or false if matched into an existing waiting opponent's room.
 * @return Assigned room ID.
 */
unsigned int RoomManager::joinOrCreateHeadToHeadRoom(const LoggedUser& user, bool& outIsAdmin)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Search for an open 1v1 matchmaking room with exactly one waiting opponent.
    for (auto& entry : m_rooms)
    {
        Room& room = entry.second;
        const RoomData meta = room.getMetadataStats();
        if (meta.isHeadToHead && !meta.isActive && room.getAllUsers().size() == 1)
        {
            if (room.addUser(user) == static_cast<int>(Protocol::STATUS_OK))
            {
                outIsAdmin = false;
                return meta.id;
            }
        }
    }

    // No opponent waiting; create a new private 1v1 room and wait as admin.
    RoomData h2hData;
    h2hData.id = m_nextRoomId++;
    h2hData.name = "1v1 Match #" + std::to_string(h2hData.id);
    h2hData.maxPlayers = Protocol::HEAD_TO_HEAD_MAX_PLAYERS;
    h2hData.numOfQuestionsInGame = Protocol::HEAD_TO_HEAD_QUESTION_COUNT;
    h2hData.timePerQuestion = Protocol::HEAD_TO_HEAD_TIMEOUT_SEC;
    h2hData.isActive = false;
    h2hData.isHeadToHead = true;

    m_rooms.emplace(h2hData.id, Room(h2hData, user));
    outIsAdmin = true;
    return h2hData.id;
}
