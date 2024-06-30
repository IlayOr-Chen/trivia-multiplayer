#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "LoginManager.h"

#pragma warning(push)
#pragma warning(disable : 26495)

struct RoomData 
{
	unsigned int id;
	std::string name;
	unsigned int maxPlayers;
	unsigned int numOfQuestionsInGame;
	unsigned int timePerQuestion;
	bool isActive;

} typedef RoomData;

#pragma warning(pop)

class Room 
{
public:
	Room() = default;
	Room(RoomData theRoomData, LoggedUser users);
	~Room();
	int addUser(LoggedUser user);
	int removeUser(LoggedUser user);
	std::vector<std::string> getAllUsers();

	std::vector<LoggedUser> getLoggedUsers() const
	{
		return m_users;
	}

	unsigned int getActive()  const
	{
		return m_metadata.isActive;
	}

	void setActive(const bool active)
	{
		m_metadata.isActive = active;
	}

	std::string getName() const
	{
		return m_metadata.name;
	}

	void setRoomId(unsigned int roomId)
	{
		m_metadata.id = roomId;
	}
	unsigned int getRoomId()
	{
		return m_metadata.id;
	}

	RoomData getMetadataStats() const
	{
		return m_metadata;
	}

private:
	RoomData m_metadata;
	std::vector<LoggedUser> m_users;

};


class RoomManager : public Room
{
public:
	int createRoom(LoggedUser user, RoomData dataOfRoom);
	int deleteRoom(int roomId);
	unsigned int getRoomState(int roomId);
	std::vector <RoomData> getRooms();
	Room& getRoom(int roomID);
	unsigned int getCurrRoomId();

private:
	static unsigned int currRoomId;
	std::map<int, Room> m_rooms;
			//RoomId

};
