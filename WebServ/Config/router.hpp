# ifndef ROUTER_HPP
# define ROUTER_HPP
# include <string>
#include "../Request/HttpRequest.hpp"
# include "ServerConfig.hpp"


class HttpRequest;
struct ClientState;
class RouteResult;

enum RouteType {
    ROUTE_STATIC_FILE,
    ROUTE_CGI,
    ROUTE_ERROR,
    ROUTE_DIRECTORY,
    ROUTE_REDIRECT,
    UKNOWN,
};

class RouteResult {
    public:
        RouteType type;
        std::string path;
        int statusCode;
        bool autoindex;
        std::string root;
        std::vector<std::string> index_files;
        size_t client_max_body_size;

        RouteResult();
        RouteResult(RouteType type, const std::string& path, int status);
        RouteResult routeRequest(const HttpRequest& request, ClientState &cs);
};

# endif