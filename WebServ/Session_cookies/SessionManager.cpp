#include "SessionManager.hpp"

#include <sstream>
#include <cstdlib>
#include <ctime>

SessionManager::SessionManager(){

    std::srand(std::time(NULL));
}

SessionManager::~SessionManager() {}

std::string SessionManager::generateSessionId()
{
    const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const size_t length = 32;
    std::string sessionId;

    for (size_t i = 0; i < length; i++)
        sessionId += charset[std::rand() % (sizeof(charset) - 1)];

    return sessionId;
}


void SessionManager::attachSession(HttpRequest &req, HttpResponse &res)
{
    std::string sessionId;
    bool isNew = false;

    
    if (req.cookies.find("session_id") != req.cookies.end())
    {
        sessionId = req.cookies["session_id"];
        if (!sessionId.empty() && _sessions.find(sessionId) != _sessions.end())
        {
            
            req.session = &_sessions[sessionId];
            req.session->last_activity = std::time(NULL);
            res.headers["Set-Cookie"] = "session_id=" + sessionId + "; Path=/; HttpOnly";
        }
        else
            isNew = true;
    }
    else
        isNew = true;

    if (isNew){

        sessionId = generateSessionId();
    
        Session newSession;
        newSession.user = sessionId;
        newSession.last_activity = std::time(NULL);
        _sessions[sessionId] = newSession;
    
        req.session = &_sessions[sessionId];
    
        res.headers["Set-Cookie"] = "session_id=" + sessionId + "; Path=/; HttpOnly";
    }

}




void SessionManager::cleanExpiredSessions()
{
    time_t now = std::time(NULL);

    for (std::map<std::string, Session>::iterator it = _sessions.begin();
         it != _sessions.end(); )
    {
        if (now - it->second.last_activity > 300){
            _sessions.erase(it++);
        }
        else
            ++it;
    }
}
