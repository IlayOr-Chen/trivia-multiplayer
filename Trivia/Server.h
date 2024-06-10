#pragma once
#include "Communicator.h"
#include "IDataBase.h"

class Server
{
public:
	Server();
	~Server();
	void run();

private:
	void checkForExit();

	IDataBase* m_database;
	Communicator m_communicator;
	RequestHandlerFactory m_handlerFactory;


};

