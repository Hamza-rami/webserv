#pragma once

#include "HttpRequest.hpp"

class HttpRequest;

class HttpParser
{

    public:
        HttpParser();
        ~HttpParser();
        HttpRequest parse(const std::string &rawRequest);
};


