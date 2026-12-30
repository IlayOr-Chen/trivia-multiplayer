#include "RoomManager.h"
#include "ProtocolConstants.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

Room::Room(const RoomData& roomData, const LoggedUser& admin)
    : m_metadata(roomData)
{
    m_users.push_back(admin);
}

Room::~Room()
{
    m_users.clear();
}

int Room::addUser(const LoggedUser& user)
{
    if (m_metadata.isActive)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    if (m_users.size() >= m_metadata.maxPlayers)
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    if (std::find(m_users.begin(), m_users.end(), user) != m_users.end())
    {
        return static_cast<int>(Protocol::STATUS_FAIL);
    }

    m_users.push_back(user);
    return static_cast<int>(Protocol::STATUS_OK);
}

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

bool RoomManager::hasRoom(unsigned int roomId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_rooms.find(roomId) != m_rooms.end();
}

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

std::vector<RoomData> RoomManager::getRooms() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<RoomData> rooms;
    rooms.reserve(m_rooms.size());

    for (const auto& entry : m_rooms)
    {
        const RoomData meta = entry.second.getMetadataStats();
        // Exclude dedicated 1v1 matchmaking rooms and already-started rooms from public browse list.
        if (!meta.isHeadToHead && !meta.isActive)
        {
            rooms.push_back(meta);
        }
    }

    return rooms;
}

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

unsigned int RoomManager::joinOrCreateHeadToHeadRoom(const LoggedUser& user, bool& outIsAdmin)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    // Look for an open 1v1 matchmaking room with exactly one waiting opponent.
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

    // No waiting opponent found; create a new 1v1 room and wait as admin.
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
