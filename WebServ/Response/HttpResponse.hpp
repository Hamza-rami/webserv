#pragma once 


#include <iostream>
#include <string>
#include <sstream>
#include <map>

class HttpResponse
{
    public:
        std::string statusCode;
        std::string version;
        int code;
        std::map<std::string, std::string> headers;
        std::string body;

        std::string toString() const;

        
};

std::string reasonphrase(int code);


