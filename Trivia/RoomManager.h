#pragma once

#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "LoginManager.h"

/**
 * @brief Immutable configuration and runtime flags describing a trivia room.
 */
struct RoomData
{
    unsigned int id = 0;
    std::string name;
    unsigned int maxPlayers = 0;
    unsigned int numOfQuestionsInGame = 0;
    unsigned int timePerQuestion = 0;
    bool isActive = false;
    bool isHeadToHead = false;
};

/**
 * @brief Represents a single multiplayer trivia room and its connected players.
 */
class Room
{
public:
    Room() = default;

    /**
     * @brief Constructs a room initialized with its metadata and founding admin user.
     * @param roomData Configuration metadata for the room.
     * @param admin User who created the room.
     */
    Room(const RoomData& roomData, const LoggedUser& admin);

    ~Room();

    /**
     * @brief Adds a player to the room if it is open, not full, and the player is not already present.
     * @param user Player attempting to join.
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    int addUser(const LoggedUser& user);

    /**
     * @brief Removes a player from the room.
     * @param user Player to remove.
     * @return Protocol::STATUS_OK if found and removed; Protocol::STATUS_FAIL otherwise.
     */
    int removeUser(const LoggedUser& user);

    /**
     * @brief Returns a snapshot of usernames currently inside this room.
     * @return Vector of usernames.
     */
    std::vector<std::string> getAllUsers() const;

    /**
     * @brief Returns a snapshot of LoggedUser objects currently inside this room.
     * @return Vector of LoggedUser records.
     */
    std::vector<LoggedUser> getLoggedUsers() const { return m_users; }

    /**
     * @brief Checks whether the game has started in this room.
     * @return True if active/in-game; false if waiting in lobby.
     */
    bool isActive() const { return m_metadata.isActive; }

    /**
     * @brief Updates the active (in-game) state of the room.
     * @param active True when gameplay begins; false otherwise.
     */
    void setActive(bool active) { m_metadata.isActive = active; }

    /**
     * @brief Returns the display name of the room.
     * @return Room name string.
     */
    const std::string& getName() const { return m_metadata.name; }

    /**
     * @brief Sets the unique numeric room identifier.
     * @param roomId Assigned room identifier.
     */
    void setRoomId(unsigned int roomId) { m_metadata.id = roomId; }

    /**
     * @brief Returns the unique numeric room identifier.
     * @return Room identifier.
     */
    unsigned int getRoomId() const { return m_metadata.id; }

    /**
     * @brief Returns the complete metadata structure for this room.
     * @return RoomData snapshot.
     */
    RoomData getMetadataStats() const { return m_metadata; }

private:
    RoomData m_metadata;
    std::vector<LoggedUser> m_users;
};

/**
 * @brief Thread-safe manager owning the lifecycle of all active trivia rooms.
 *
 * Uses composition (holds a map of Room instances) rather than inheriting from Room.
 */
class RoomManager
{
public:
    RoomManager() = default;
    ~RoomManager() = default;

    /**
     * @brief Creates a new room with a unique auto-incremented ID.
     * @param admin User creating the room.
     * @param roomData Requested room configuration.
     * @return Positive room ID on success; Protocol::INVALID_ROOM_ID on failure.
     */
    unsigned int createRoom(const LoggedUser& admin, RoomData roomData);

    /**
     * @brief Deletes an existing room by ID.
     * @param roomId Identifier of the room to delete.
     * @return Protocol::STATUS_OK if deleted; Protocol::STATUS_FAIL if not found.
     */
    int deleteRoom(unsigned int roomId);

    /**
     * @brief Checks whether a room with the given ID currently exists.
     * @param roomId Identifier of the room.
     * @return True if the room exists; false otherwise.
     */
    bool hasRoom(unsigned int roomId) const;

    /**
     * @brief Returns whether a room's game has started.
     * @param roomId Identifier of the room.
     * @return 1 if active, 0 if waiting or not found.
     */
    unsigned int getRoomState(unsigned int roomId) const;

    /**
     * @brief Returns metadata for all non-private waiting/active rooms.
     * @return Vector of RoomData snapshots.
     */
    std::vector<RoomData> getRooms() const;

    /**
     * @brief Retrieves a reference to an existing room.
     * @param roomId Identifier of the room.
     * @return Reference to the Room object.
     * @throws std::out_of_range If no room exists with @p roomId.
     */
    Room& getRoom(unsigned int roomId);

    /**
     * @brief Adds a player to a specific room in a thread-safe manner.
     * @param roomId Identifier of the target room.
     * @param user Player attempting to join.
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    int addUserToRoom(unsigned int roomId, const LoggedUser& user);

    /**
     * @brief Removes a player from a specific room in a thread-safe manner.
     * @param roomId Identifier of the target room.
     * @param user Player to remove.
     * @return Protocol::STATUS_OK on success; Protocol::STATUS_FAIL otherwise.
     */
    int removeUserFromRoom(unsigned int roomId, const LoggedUser& user);

    /**
     * @brief Removes a user from any room they belong to (used on disconnect cleanup).
     * @param username Username of the disconnecting player.
     */
    void removeUserFromAllRooms(const std::string& username);

    /**
     * @brief Returns a thread-safe snapshot of a room's metadata and player usernames.
     * @param roomId Identifier of the room.
     * @param outMetadata Output room metadata.
     * @param outPlayers Output player username list.
     * @return True if the room exists; false otherwise.
     */
    bool getRoomSnapshot(unsigned int roomId, RoomData& outMetadata, std::vector<std::string>& outPlayers) const;

    /**
     * @brief Returns a thread-safe snapshot of LoggedUser members in a room.
     * @param roomId Identifier of the room.
     * @return Vector of LoggedUser members, or empty vector if room does not exist.
     */
    std::vector<LoggedUser> getRoomLoggedUsers(unsigned int roomId) const;

    /**
     * @brief Marks a room as active (game started).
     * @param roomId Identifier of the room.
     * @param active Desired active state.
     * @return True if the room was found and updated.
     */
    bool setRoomActive(unsigned int roomId, bool active);

    /**
     * @brief Matches a player into an existing waiting 1v1 Head-to-Head room or creates a new one.
     * @param user Player entering Head-to-Head matchmaking.
     * @param outIsAdmin Output flag set to true if the player created a new 1v1 room (waiting),
     *                   or false if they joined an existing waiting opponent.
     * @return Assigned room ID, or Protocol::INVALID_ROOM_ID on error.
     */
    unsigned int joinOrCreateHeadToHeadRoom(const LoggedUser& user, bool& outIsAdmin);

private:
    unsigned int m_nextRoomId = Protocol::FIRST_ROOM_ID;
    std::map<unsigned int, Room> m_rooms;
    mutable std::mutex m_mutex;
};
