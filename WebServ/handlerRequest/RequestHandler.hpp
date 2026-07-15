#pragma once 

#include "../Request/HttpRequest.hpp"
#include "../Response/HttpResponse.hpp"
#include ".././Config/ServerConfig.hpp"
#include ".././Config/router.hpp"
#include ".././server/server.hpp"

class HttpRequest;
struct ClientState;
class RouteResult;

class RequestHandler
{

    public:
        std::string getMimeType(const std::string &path);
        void handleGet(const HttpRequest &req, ClientState &cs, RouteResult &route);
        void handleRequest(const HttpRequest &req, ClientState &cs);
        void handlePost(const HttpRequest & req, ClientState &cs, RouteResult &route );
        void handleDelete(const HttpRequest &req, ClientState &cs);
        void handleRedirect(const HttpRequest &req, const RouteResult &route, ClientState &cs);
        void handleCGI(const HttpRequest &req, const RouteResult &route, ClientState &cs);
        static std::string to_str(long long a);
        static std::string to_str(size_t n);
        static std::string to_str(int n);
        static std::string urldecoded(std::string input);

        
    
};
bool isFile(const std::string &path);





