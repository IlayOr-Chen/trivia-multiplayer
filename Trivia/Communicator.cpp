#include "Communicator.h"
#include <exception>
#include <string>
#include <thread>
#include <iostream>
#include <vector>
#include <time.h>

#define PORT 5732

Communicator::Communicator(RequestHandlerFactory& factory) : m_handlerFactory(factory)
{
	_serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (_serverSocket == INVALID_SOCKET)
		throw std::exception(__FUNCTION__ " - socket");
}

Communicator::~Communicator()
{
	try
	{
		// the only use of the destructor should be for freeing 
		// resources that was allocated in the constructor
		closesocket(_serverSocket);
		m_clients.clear();
	}
	catch (...) {}
}


void Communicator::bindAndListen()
{
	struct sockaddr_in sa = { 0 };
	
	sa.sin_port = htons(PORT);// port that server will listen for
	sa.sin_family = AF_INET;   // must be AF_INET
	sa.sin_addr.s_addr = INADDR_ANY;    // when there are few ip's for the machine. We will use always "INADDR_ANY"

	// Connects between the socket and the configuration (port and etc..)
	if (bind(_serverSocket, (struct sockaddr*)&sa, sizeof(sa)) == SOCKET_ERROR)
		throw std::exception(__FUNCTION__ " - bind");

	// Start listening for incoming requests of clients
	if (listen(_serverSocket, SOMAXCONN) == SOCKET_ERROR)
		throw std::exception(__FUNCTION__ " - listen");
	std::cout << "Listening on port " << PORT << std::endl;

	while (true)
	{
		// the main thread is only accepting clients 
		// and add then to the list of handlers
		std::cout << "Waiting for client connection request" << std::endl;

		startHandleRequests();
	}
}

void Communicator::startHandleRequests()
{
	// this accepts the client and create a specific socket from server to this client
	// the process will not continue until a client connects to the server
	SOCKET client_socket = accept(_serverSocket, NULL, NULL);
	if (client_socket == INVALID_SOCKET)
		throw std::exception(__FUNCTION__);

	std::cout << "Client accepted. Server and client can speak" << std::endl;
	// the function that handle the conversation with the client
	std::thread clientT(&Communicator::handleNewClient, this, client_socket);
	clientT.detach();
}

void Communicator::handleNewClient(SOCKET clientSocket)
{
	const int MAX_SIZE = 4096, DATA_BYTE = 5;
	const char* msg = "Hello";

	try
	{
		if (send(clientSocket, msg, int(std::string(msg).size()), 0) == INVALID_SOCKET)
		{
			throw std::exception("Error while sending message to client");
		}
		
		while (true)
		{
			try
			{
				std::vector<unsigned char> buff(MAX_SIZE);
				// receive the message 
				int res = recv(clientSocket, reinterpret_cast<char*>(buff.data()), MAX_SIZE, 0);
				if (res == INVALID_SOCKET)
				{
					std::string s = "Error while recieving from socket: ";
					s += std::to_string(clientSocket);
					throw std::exception(s.c_str());
				}
				
				RequestInfo reqInfo;

				// convert the code of the request from binary to int
				std::string code(buff.begin(), buff.begin() + NUM_OF_BITS);
				reqInfo.id = RequestId(bitsToInt(code));
				
				time_t currTime;
				reqInfo.receivalTime = time(&currTime);

				std::vector<unsigned char> data;
				for (int i = DATA_BYTE * NUM_OF_BITS; i < res; i++)
				{
					data.push_back(buff[i]);
				}
				reqInfo.buffer = data;
				
				// check if the client isn't in the map, if so, create a new instance of LoginRequestHandler
				if (m_clients.find(clientSocket) == m_clients.end())
				{
					m_clients[clientSocket] = (IRequestHandler*) new LoginRequestHandler(this->m_handlerFactory);
				}

				IRequestHandler* client = m_clients[clientSocket];
				
				// check if the request is relevant - a Login or a SignUp request.
				if (client->isRequestRelevant(reqInfo))
				{
					RequestResult reqResult = client->handleRequest(reqInfo);
					std::vector<unsigned char> response = reqResult.response;
					
					// send the response to the client
					if (send(clientSocket, reinterpret_cast<char*>(response.data()), int(response.size()), 0) == INVALID_SOCKET)
					{
						throw std::exception("Error while sending message to client");
					}
				}
			}
			catch (const std::exception& e)
			{
				std::cerr << "ERROR sending a message to the client: " << e.what() << "\n";
				break;
			}
		}
		// Closing the socket (in the level of the TCP protocol)
		closesocket(clientSocket);
	}
	catch (const std::exception& e)
	{
		std::cerr << "Exception was caught in function clientHandler. socket=" << std::to_string(clientSocket) << ", what=Error while receiving from socket : " << std::to_string(clientSocket) << std::endl;
		std::cerr << "Received exit message from client" << std::endl;
		std::cerr << "ERROR: " << e.what() << "\n";

		closesocket(clientSocket);
	}
}

int Communicator::bitsToInt(const std::string& bits)
{
	int result = 0;

	for (char bit : bits) 
	{
		result = (result << 1) | (bit - '0');
	}

	return result;
}