#include <iostream>
#include <sstream>
#include <thread>
#include <string>
#include <vector>
#include <array>
#include "../include/ConnectionHandler.h"
#include "../include/StompProtocol.h"
#include "../include/event.h"

void readTask(ConnectionHandler& connection, StompProtocol& protocol) {
    while (protocol.isConnected()) {
        std::string frame;
        if (!connection.getFrame(frame)) {
            std::cout << "Disconnected from server" << std::endl;
			protocol.disconnect();
            //protocol.terminateProgram();
            break;
        }
        // Process the frame
        protocol.processFrame(frame); 
    }
}

std::vector<std::string> splitCommand(std::string commnad) {
	std::istringstream iss(commnad);
    std::vector<std::string> arguments;
    std::string argument;

    while (iss >> argument) {
        arguments.push_back(argument);
    }
    return arguments;
}

std::array<std::string, 2> splitHostPort(const std::string& hostPort) {
    auto nek = hostPort.find(':');
    if (nek == std::string::npos)
        throw std::invalid_argument("Missing ':'");

    return {
        hostPort.substr(0, nek),
        hostPort.substr(nek + 1)
    };
}

int main(int argc, char *argv[]) {
	// TODO: implement the STOMP client
	StompProtocol protocol;
	ConnectionHandler connection;
	//std::string username;
	std::thread receiverThread;

	std::string command;
	

	while (!protocol.shouldTerminate())
	{
		std::getline(std::cin, command);
		std::vector<std::string> commandArgs = splitCommand(command);

		if (commandArgs[0] == "login") {
			if (protocol.isConnected()) {
				std::cout << "The client is already logged in, log out before trying again" << std::endl;
				continue;
			}
			std::array<std::string, 2> splittedHostPort = splitHostPort(commandArgs[1]);
			connection.setHost(splittedHostPort[0]);
			connection.setPort(static_cast<short>(std::stoi(splittedHostPort[1])));
			if (!connection.connect()){
				std::cout << "Could not connect to server" << std::endl;
				continue;
			}
			receiverThread = std::thread(readTask, std::ref(connection), std::ref(protocol));
			protocol.setUsername(commandArgs[2]);
			std::string frame = protocol.connectFrame(splittedHostPort[0], commandArgs[2], commandArgs[3]);
			connection.sendFrame(frame);


			protocol.waitForResponse();
			if (protocol.isConnected()) {
				std::cout << "Login successful" << std::endl;
			}

		} else if (commandArgs[0] == "join") {
			if (!protocol.isConnected()) {
				std::cout << "Connect to the server first!" << std::endl;
				continue;
			}
			std::string frame = protocol.subscribeFrame(commandArgs[1]);
			connection.sendFrame(frame);

			protocol.waitForResponse();

			if (!protocol.shouldTerminate()) {
				std::cout << "Joined channel " << commandArgs[1] << std::endl;
			}

		} else if (commandArgs[0] == "exit") {
			if (!protocol.isConnected()) {
				std::cout << "Connect to the server first!" << std::endl;
				continue;
			}
			std::string frame = protocol.unsubscribeFrame(commandArgs[1]);
			connection.sendFrame(frame);

			protocol.waitForResponse();
			if (!protocol.shouldTerminate()) {
				std::cout << "Exited channel " << commandArgs[1] << std::endl;
			}

		} else if (commandArgs[0] == "report") {
			if (!protocol.isConnected()) {
				std::cout << "Connect to the server first!" << std::endl;
				continue;
			}
			names_and_events newEvents = parseEventsFile(commandArgs[1]);
			for (Event event : newEvents.events){
				std::string body = event.toString(protocol.getUsername(), commandArgs[1]);
				std::string destination = newEvents.team_a_name + "_" + newEvents.team_b_name;
				std::string frame = protocol.sendFrame(destination, body);
				protocol.addEvent(event, protocol.getUsername());
				connection.sendFrame(frame);
				
			}

		} else if (commandArgs[0] == "summary") {
			if (!protocol.isConnected()) {
				std::cout << "Connect to the server first!" << std::endl;
				continue;
			}
			protocol.summarize(commandArgs[1], commandArgs[2], commandArgs[3]);

		} else if (commandArgs[0] == "logout") {
			if (!protocol.isConnected()) {
				std::cout << "Connect to the server first!" << std::endl;
				continue;
			}
			std::string frame = protocol.disconnectFrame();
			connection.sendFrame(frame);
			protocol.waitForResponse();

			protocol.disconnect();
			connection.close();
			if (receiverThread.joinable()) {
				receiverThread.join();
			}

		} else if (commandArgs[0] == "quit") {
			if (protocol.isConnected()) {
				std::string frame = protocol.disconnectFrame();
				connection.sendFrame(frame);
				protocol.waitForResponse();
				protocol.disconnect();
				connection.close();
				if (receiverThread.joinable()) {
					receiverThread.join();
				}
			}
			protocol.terminateProgram();
		}

	}

	return 0;
}