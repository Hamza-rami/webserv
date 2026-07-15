#include "HttpParser.hpp"
#include <sstream>
#include <cstdlib>
#include <fstream>

HttpParser::HttpParser(){}

HttpParser::~HttpParser(){}


void parseCookies(const std::string &cookieHeader, HttpRequest &request)
{
    std::istringstream stream(cookieHeader);
    std::string cookie;

    while (std::getline(stream, cookie, ';'))
    {
        size_t eq = cookie.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = cookie.substr(0, eq);
        std::string value  = cookie.substr(eq + 1);

        while (!key.empty() && key[0] == ' ')
            key.erase(0, 1);
        while (!value.empty() && value[0] == ' ')
            value.erase(0, 1);

        request.cookies[key] = value;
    }
}



HttpRequest HttpParser::parse(const std::string &filepath){

    HttpRequest request;
    
    std::ifstream file(filepath.c_str(), std::ios::in | std::ios::binary);
    if (!file)
        throw HttpException(500, "Internal Server Error");
        
    std::string line;
    std::string headerPart;
    while (std::getline(file, line))
    {
        headerPart += line + "\n";
        if (line == "\r" || line == "")
            break;
    }

    std::istringstream stream(headerPart);

    if (!std::getline(stream, line)){
        throw HttpException(400, "Bad Request: Empty request line");
    }

    if (!line.empty() && line[line.size() - 1] == '\r')
        line.erase(line.size() - 1);
    bool checkflag = false;
    for (size_t i = 0; i < line.size(); i++)
    {
        if (line[i] == ' ' && line[i + 1] == ' '){
            checkflag = true;
        }
    }
    std::istringstream rqline(line);
    rqline >> request.method;
    rqline >> request.path;
    rqline >> request.version;

    if (request.method == "GET" && (request.path.find("/cgi-bin/") == std::string::npos)){
        size_t pos = request.path.find('?');
    
        if (pos != std::string::npos)
            request.path = request.path.substr(0, pos);

    }

    if (checkflag)
        throw HttpException(400, "Bad Request");
    
    request.path = RequestHandler::urldecoded(request.path);
    
    request.body = filepath;

    while (std::getline(stream, line)){
        
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.empty())
            break;
        size_t coloPos = line.find(':');
        if (coloPos == std::string::npos)
            continue;

        std::string key;
        for (size_t i = 0; i < coloPos; i++)
            key += line[i];
        std::string value;
        for (size_t i = coloPos + 1; i < line.size(); i++)
            value += line[i];
        
        while (!value.empty() && value[0] == ' '){
            value.erase(0, 1);
        }
        for (size_t i = 0; i < key.size(); i++) {
            if (key[i] >= 'A' && key[i] <= 'Z')
                key[i] = std::tolower(key[i]);
        }
        request.headers[key] = value;

        if(key == "cookie" || key == "Cookie"){
            parseCookies(value, request);
        }
    }

    std::set<std::string> validMethods;
    validMethods.insert("GET");
    validMethods.insert("POST");
    validMethods.insert("DELETE");

    if (validMethods.find(request.method) == validMethods.end()){
        throw HttpException(405, "Method Not Allowed");
    }
    if (request.version != "HTTP/1.0" && request.version != "HTTP/1.1"){
        throw HttpException(505, "HTTP Version Not Supported");
    }

    if (request.version == "HTTP/1.1" && request.headers.find("host") == request.headers.end()){
        throw HttpException(400, "Bad Request: missing Host header");
    }
    return request;
}