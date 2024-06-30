#include "RoomManager.h"

#define OK 1
#define FAIL 0

unsigned int RoomManager::currRoomId = 1;

Room::Room(RoomData metadata, LoggedUser admin) : m_metadata(metadata)
{
    addUser(admin);
}

Room::~Room()
{
    m_users.clear();
}

int Room::addUser(LoggedUser user)
{
    try 
    {
        this->m_users.push_back(user);
        return OK;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during adding user to room: " << e.what() << std::endl;
        return FAIL;
    }
}

int Room::removeUser(LoggedUser user)
{
    try 
    {
        auto it = std::find(this->m_users.begin(), this->m_users.end(), LoggedUser(user));
        if (it != this->m_users.end())
        {
            this->m_users.erase(it);
            return OK;
        }
        return FAIL;

    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during removing user from room: " << e.what() << std::endl;
        return FAIL;
    }
}


std::vector<std::string> Room::getAllUsers()
{
    try 
    {
        std::vector <std::string> users;
        for (int i = 0; i < this->m_users.size(); i++) {
            users.push_back(this->m_users[i].getUserName());
        }
        return users;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during returning the users in the room: " << e.what() << std::endl;
        return std::vector<std::string>();
    }
}


// return the new room id
int RoomManager::createRoom(LoggedUser admin, RoomData metadata)
{
    try 
    {
        if (this->m_rooms.find(metadata.id) != this->m_rooms.end())
        {
            std::cout << "Cant create room, room already exist.";
        }
        metadata.id = this->currRoomId;
        Room newRoom = Room(metadata, admin);
        this->m_rooms.insert(std::pair<int, Room>(metadata.id, newRoom));
        this->currRoomId++;

        return metadata.id;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during creating the room: " << e.what() << std::endl;
        return FAIL;
    }
}

int RoomManager::deleteRoom(int roomId)
{
    try 
    {
        Room& room = getRoom(roomId);
        room.setRoomId(-1);

        auto it = m_rooms.find(roomId);
        if (it != m_rooms.end()) 
        {
            m_rooms.erase(it);
            return OK;
        }
        else
        {
            return FAIL;
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception during deleting the room: " << e.what() << std::endl;
        return FAIL;
    }
}

unsigned int RoomManager::getRoomState(int roomId)
{
    Room myRoom = m_rooms[roomId];
    return myRoom.getActive();
}


std::vector<RoomData> RoomManager::getRooms()
{
    std::vector<RoomData> rooms;
    std::map<int, Room>::iterator it = this->m_rooms.begin();

    for (; it != this->m_rooms.end(); it++)
    {
        rooms.push_back(it->second.getMetadataStats());
    }

    return rooms;
}

Room& RoomManager::getRoom(int roomID)
{
    return m_rooms[roomID];
}

unsigned int RoomManager::getCurrRoomId()
{
    return currRoomId;
}