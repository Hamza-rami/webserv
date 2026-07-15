#pragma once


#include <iostream>
#include <map>
#include <set>
#include ".././httpExecption/HttpException.hpp"
#include ".././Session_cookies/Session.hpp"

class HttpRequest
{
    public:
        std::string method;
        std::string path;
        std::string version;
        std::map< std::string, std::string > headers;
        std::string body;
        std::map<std::string, std::string> cookies;
        Session *session;
    public:
        HttpRequest();
        ~HttpRequest();
};






