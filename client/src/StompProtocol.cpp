#include "../include/StompProtocol.h"

StompProtocol::StompProtocol() : connected(false), terminate(false), nextSubId(1), nextReceiptId(1) {}

void StompProtocol::waitForResponse() {
    std::unique_lock<std::mutex> lock(mtx);
    _cv.wait(lock, [this] { return _responseReceived; });
    _responseReceived = false; // Reset for next time
}

void StompProtocol::notifyResponse() {
    std::lock_guard<std::mutex> lock(mtx);
    _responseReceived = true;
    _cv.notify_one();
}


std::string StompProtocol::connectFrame(const std::string& host, const std::string& username, const std::string& password) {
    std::lock_guard<std::mutex> lock(mtx);
    connected = true;
    return "CONNECT\n"
           "accept-version:1.2\n"
           "host:" + host +"\n"
           "login:" + username + "\n"
           "passcode:" + password + "\n"
           "\n"
           "\0";
}

std::string StompProtocol::disconnectFrame() {
    std::lock_guard<std::mutex> lock(mtx);

    int receipt = nextReceiptId++;
    subscriptions.clear();
    //connected = false;

    return "DISCONNECT\n"
           "receipt:" + std::to_string(receipt) + "\n"
           "\n"
           "\0";
}

std::string StompProtocol::subscribeFrame(const std::string& destination) {
    std::lock_guard<std::mutex> lock(mtx);

    int subscriptionId = nextSubId++;
    int receipt = nextReceiptId++;
    subscriptions.insert({subscriptionId, destination});

    return "SUBSCRIBE\n"
           "destination:/" + destination + "\n"
           "receipt:" + std::to_string(receipt) + "\n"
           "id:" + std::to_string(subscriptionId) + "\n"
           "\n"
           "\0";
}

std::string StompProtocol::unsubscribeFrame(const std::string& destination) {
    std::lock_guard<std::mutex> lock(mtx);
    auto id = (subscriptions.right.find(destination)) -> second; // assuming valid input as stated by the instructions
    subscriptions.right.erase(destination);
    int receipt = nextReceiptId++;

    return "UNSUBSCRIBE\n"
           "id:" + std::to_string(id) + "\n"
           "receipt:" + std::to_string(receipt) + "\n"
           "\n"
           "\0";
}

std::string StompProtocol::sendFrame(const std::string& destination, const std::string& body) {
    std::lock_guard<std::mutex> lock(mtx);
    // int receiptId = nextReceiptId++;
    return "SEND\n"
           "destination:/" + destination + "\n"
           // "receipt:" + std::to_string(receiptId) + "\n"
           "\n" +
           body +
           "\0";
}

void StompProtocol::processFrame(const std::string& frame) {
    Frame parsedFrame = parseFrame(frame);

    if (parsedFrame.command == "CONNECTED") {
        notifyResponse();
    } 
    else if (parsedFrame.command == "RECEIPT") {
        notifyResponse();
    }
    else if (parsedFrame.command == "ERROR") {
        std::cout << "STOMP Error: " << frame << std::endl;
        {
            std::lock_guard<std::mutex> lock(mtx);
            this->terminate = true;
        }
        
        notifyResponse();
    }
    else if (parsedFrame.command == "MESSAGE") {
        std::istringstream in(parsedFrame.body);
        std::string line;
        // user
        std::getline(in, line);
        auto pos = line.find(': ');
        if (getUsername() != line.substr(pos + 1)) {
            Event newEvent = Event(parsedFrame.body);
            addEvent(newEvent, line.substr(pos + 1));
        }
    }
}

void StompProtocol::setUsername(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);
    this -> username = username;
}

std::string StompProtocol::getUsername() {
    std::lock_guard<std::mutex> lock(mtx);
    return username;
}

void StompProtocol::addEvent(const Event& event, const std::string& user) {
    std::lock_guard<std::mutex> lock(mtx);
    addEventUnlocked(event, user);
}

void StompProtocol::addEventUnlocked(const Event& event, const std::string& user) {
    std::string gameName = event.get_team_a_name() + "_" + event.get_team_b_name();
    update eventUpdate;
    eventUpdate.game_event_time = event.get_time();
    eventUpdate.before_halftime = true;
    eventUpdate.game_event_name = event.get_name();
    eventUpdate.game_event_description = event.get_discription();


    //TODO: add "is last" check? the instruction said it was assumed to be accumulative.
    if (gamesData.find(gameName) != gamesData.end()) {
        for (const auto& [key, value] : event.get_game_updates()) {
            gamesData[gameName].general_stats[key] = value;
        }
        for (const auto& [key, value] : event.get_team_a_updates()) {
            gamesData[gameName].team_a_stats[key] = value;
        }
        for (const auto& [key, value] : event.get_team_b_updates()) {
            gamesData[gameName].team_b_stats[key] = value;
        }
        if (gamesData[gameName].general_stats["before halftime"] == "false") {
            eventUpdate.before_halftime = false;
        }
        gamesData[gameName].eventsByUsers[user].insert(eventUpdate);

    } else {
        game newGame;
        newGame.team_a_name = event.get_team_a_name();
        newGame.team_b_name = event.get_team_b_name();
        
        newGame.general_stats = event.get_game_updates(); // must include before halftime = true, as it is the first event.
        newGame.team_a_stats = event.get_team_a_updates();
        newGame.team_b_stats = event.get_team_b_updates();

        std::set<update, updateComparator> events;
        events.insert(eventUpdate);
        newGame.eventsByUsers.insert({user, events});
        gamesData.insert({gameName, newGame});
    }
}

void StompProtocol::summarize(const std::string& gameName, const std::string& user, const std::string& fileLocation) {
    
    game gameCopy;
    {
        std::lock_guard<std::mutex> lock(mtx);
        gameCopy = gamesData[gameName];
    }

    std::ofstream outFile(fileLocation);
    outFile << gameCopy.team_a_name << " VS " << gameCopy.team_b_name << std::endl;
    outFile << "Game stats:" << std::endl;

    outFile << "General stats:" << std::endl;
    for (const auto& [key, value] : gameCopy.general_stats) { // apperanty already sorts itself lexicographically :)
        outFile << key << ": " << value << std::endl;
    }

    outFile << gameCopy.team_a_name << " stats:" << std::endl;
    for (const auto& [key, value] : gameCopy.team_a_stats) {
        outFile << key << ": " << value << std::endl;
    }

    outFile << gameCopy.team_b_name << " stats:" << std::endl;
    for (const auto& [key, value] : gameCopy.team_b_stats) {
        outFile << key << ": " << value << std::endl;
    }

    outFile << "Game event reports:" << std::endl;
    for(const auto& Update : gameCopy.eventsByUsers[user]) {
        outFile << Update.game_event_time << " - " << Update.game_event_name << std::endl;
        outFile << std::endl;
        outFile << Update.game_event_description << std::endl;
        outFile << std::endl;
        outFile << std::endl;
    }

    outFile.close();
}

Frame StompProtocol::parseFrame(const std::string& frameStr) {
    Frame frame;
    std::istringstream stream(frameStr);
    std::string line;

    if (std::getline(stream, line)) {
        frame.command = line;
    }

    while (std::getline(stream, line) && !line.empty()) {
        auto pos = line.find(':');
        if (pos != std::string::npos) {
            std::string key = line.substr(0, pos);
            std::string value = line.substr(pos + 1);
            frame.headers[key] = value;
        }
    }

    std::string body;
    while (std::getline(stream, line, '\0')) {
        frame.body += line;
    }

    return frame;
}

bool StompProtocol::isConnected() {
    std::lock_guard<std::mutex> lock(mtx);
    return connected;
}

void StompProtocol::disconnect() {
    std::lock_guard<std::mutex> lock(mtx);
    this -> connected = false;
}

bool StompProtocol::shouldTerminate() {
    std::lock_guard<std::mutex> lock(mtx);
    return terminate;
}

void StompProtocol::terminateProgram() {
    std::lock_guard<std::mutex> lock(mtx);
    this -> terminate = true;
}