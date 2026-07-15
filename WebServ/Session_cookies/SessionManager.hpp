#pragma once 


#include "Session.hpp"
#include ".././Response/HttpResponse.hpp"
#include ".././Request/HttpRequest.hpp"
#include <map>

class HttpRequest;
class HttpResponse;


class SessionManager
{
    private:
        std::map<std::string, Session> _sessions;
        std::string generateSessionId();
    public:
        SessionManager();
        ~SessionManager();
        void attachSession(HttpRequest &req, HttpResponse &res);
        void cleanExpiredSessions();
         
};