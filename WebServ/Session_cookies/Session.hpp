#pragma once 

#include <string>
#include <ctime>

struct Session
{
    std::string user;
    int         visits;
    time_t last_activity;

    Session() : user(""), visits(0), last_activity(0) {}
};
    





