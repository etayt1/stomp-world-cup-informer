#pragma once

#include "../include/ConnectionHandler.h"
#include "../include/event.h"
#include <mutex>
#include <map>
#include <set>
#include <boost/bimap.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

struct Frame
{
    std::string command;
    std::map<std::string, std::string> headers;
    std::string body;
};

// TODO: implement the STOMP protocol
class StompProtocol
{
    struct update
    {
        int game_event_time;
        bool before_halftime = true;
        std::string game_event_name;
        std::string game_event_description;
    };

    struct updateComparator {
        bool operator()(const update& a, const update& b) const {
            if (a.before_halftime != b.before_halftime){
                return a.before_halftime > b.before_halftime; // true first
            }
            return a.game_event_time < b.game_event_time;
        }
    };

    struct game
    {
        std::string team_a_name;
        std::string team_b_name;
        //bool BeforeHalftime;
        std::map<std::string, std::string> general_stats;
        std::map<std::string, std::string>  team_a_stats;
        std::map<std::string, std::string>  team_b_stats;
        std::map<std::string, std::set<update, updateComparator>> eventsByUsers;
    };
    
private:
    std::mutex mtx;
    std::condition_variable _cv;
    bool _responseReceived = false;
    
    bool connected, terminate;
    int nextSubId, nextReceiptId;
    std::string username;
    boost::bimap<int, std::string> subscriptions; // a two way map, instead storing subs in 2 different maps
    std::map<std::string, game> gamesData;

public:
    StompProtocol();

    void waitForResponse();
    void notifyResponse();

    std::string connectFrame(const std::string& host, const std::string& username, const std::string& password);
    std::string disconnectFrame();
    std::string subscribeFrame(const std::string& destination);
    std::string unsubscribeFrame(const std::string& destination);
    std::string sendFrame(const std::string& destination, const std::string& body);

    Frame parseFrame(const std::string& frameStr);

    void processFrame(const std::string& frame);
    void addEvent(const Event& event, const std::string& user);
    void addEventUnlocked(const Event& event, const std::string& user);
    void summarize(const std::string& gameName, const std::string& user, const std::string& fileLocation);

    void setUsername(const std::string& username);
    std::string getUsername();

    bool shouldTerminate();
    void terminateProgram();
    bool isConnected();
    void disconnect();
};
