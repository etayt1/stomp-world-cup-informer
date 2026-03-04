#include "../include/event.h"
#include "../include/json.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <algorithm>
using json = nlohmann::json;

Event::Event(std::string team_a_name, std::string team_b_name, std::string name, int time,
             std::map<std::string, std::string> game_updates, std::map<std::string, std::string> team_a_updates,
             std::map<std::string, std::string> team_b_updates, std::string discription)
    : team_a_name(team_a_name), team_b_name(team_b_name), name(name),
      time(time), game_updates(game_updates), team_a_updates(team_a_updates),
      team_b_updates(team_b_updates), description(discription)
{
}

Event::~Event()
{
}

const std::string &Event::get_team_a_name() const
{
    return this->team_a_name;
}

const std::string &Event::get_team_b_name() const
{
    return this->team_b_name;
}

const std::string &Event::get_name() const
{
    return this->name;
}

int Event::get_time() const
{
    return this->time;
}

const std::map<std::string, std::string> &Event::get_game_updates() const
{
    return this->game_updates;
}

const std::map<std::string, std::string> &Event::get_team_a_updates() const
{
    return this->team_a_updates;
}

const std::map<std::string, std::string> &Event::get_team_b_updates() const
{
    return this->team_b_updates;
}

const std::string &Event::get_discription() const
{
    return this->description;
}

Event::Event(const std::string &frame_body) : team_a_name(""), team_b_name(""), name(""), time(0), game_updates(), team_a_updates(), team_b_updates(), description("")
{
    std::istringstream in(frame_body);
    std::string line;

    // user
    std::getline(in, line);
    // file
    std::getline(in, line);

    // team a 
    std::getline(in, line); 
    team_a_name = line.substr(8);

    // team b
    std::getline(in, line);
    team_b_name = line.substr(8);

    // event name
    std::getline(in, line);
    name = line.substr(12);

    // time
    std::getline(in, line);
    time = std::stoi(line.substr(6));

    // general game updates, then team a updates and team b updates
    std::getline(in, line);
    while (std::getline(in, line) && line.rfind("\t", 0) == 0) {
        auto pos = line.find(": ", 1);
        game_updates[line.substr(1, pos - 1)] = line.substr(pos + 2);
    }
    while (std::getline(in, line) && line.rfind("\t", 0) == 0) {
        auto pos = line.find(": ", 1);
        team_a_updates[line.substr(1, pos - 1)] = line.substr(pos + 2);
    }
    while (std::getline(in, line) && line.rfind("\t", 0) == 0) {
        auto pos = line.find(": ", 1);
        team_b_updates[line.substr(1, pos - 1)] = line.substr(pos + 2);
    }

    // description
    while (std::getline(in, line)) {
        if (!description.empty())
            description += "\n";
        description += line;
    }
    
    
}

const std::string Event::toString(const std::string& username, const std::string& filepath) const {
    std::ostringstream out;


    auto pos = filepath.find_last_of("/\\");
    std::string filename =  (pos == std::string::npos) ? filepath : filepath.substr(pos + 1);

    out << "user: " << username << "\n";
    out << "file: " << filename <<"\n";
    out << "team a: " << team_a_name << "\n";
    out << "team b: " << team_b_name << "\n";
    out << "event name: " << name << "\n";
    out << "time: " << time << "\n";

    out << "general game updates:\n";
    for (const auto& [key, value] : game_updates) {
        out << "\t" << key << ": " << value << "\n";
    }

    out << "team a updates :\n";
    for (const auto& [key, value] : team_a_updates) {
        out << "\t" << key << ": " << value << "\n";
    }

    out << "team b updates :\n";
    for (const auto& [key, value] : team_b_updates) {
        out << "\t" << key << ": " << value << "\n";
    }

    out << "description:\n";
    out << description;

    return out.str();
}

names_and_events parseEventsFile(std::string json_path)
{
    std::ifstream f(json_path);
    json data = json::parse(f);

    std::string team_a_name = data["team a"];
    std::string team_b_name = data["team b"];

    // run over all the events and convert them to Event objects
    std::vector<Event> events;
    for (auto &event : data["events"])
    {
        std::string name = event["event name"];
        int time = event["time"];
        std::string description = event["description"];
        std::map<std::string, std::string> game_updates;
        std::map<std::string, std::string> team_a_updates;
        std::map<std::string, std::string> team_b_updates;
        for (auto &update : event["general game updates"].items())
        {
            if (update.value().is_string())
                game_updates[update.key()] = update.value();
            else
                game_updates[update.key()] = update.value().dump();
        }

        for (auto &update : event["team a updates"].items())
        {
            if (update.value().is_string())
                team_a_updates[update.key()] = update.value();
            else
                team_a_updates[update.key()] = update.value().dump();
        }

        for (auto &update : event["team b updates"].items())
        {
            if (update.value().is_string())
                team_b_updates[update.key()] = update.value();
            else
                team_b_updates[update.key()] = update.value().dump();
        }
        
        events.push_back(Event(team_a_name, team_b_name, name, time, game_updates, team_a_updates, team_b_updates, description));
    }
    names_and_events events_and_names{team_a_name, team_b_name, events};

    return events_and_names;
}