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
	unsigned int isActive;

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

	unsigned int getActive() 
	{
		return m_metadata.isActive;
	}

	std::string getName() 
	{
		return m_metadata.name;
	}

	RoomData getMetadataStats()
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
