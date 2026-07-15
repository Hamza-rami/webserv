# include "router.hpp"
#include "../Request/HttpRequest.hpp"
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"
#include <sys/stat.h>

RouteResult::RouteResult(RouteType type, const std::string& path, int status) 
    : type(type), path(path), statusCode(status) {}

RouteResult::RouteResult()
    : type(ROUTE_ERROR),
    path(""),
    statusCode(0),
    autoindex(false),
    root(""),
    client_max_body_size(0)
    {}

const LocationConfig* findLocation(const ServerConfig& server, const std::string& url) {
    const LocationConfig* best = NULL;
    size_t bestLen = 0;

    for (size_t i = 0; i < server.locations.size(); i++) {
        const std::string& path = server.locations[i].path;
        if (path == "/") {
            if (best == NULL) {
                best = &server.locations[i];
                bestLen = 1;
            }
            continue;
        }
        if (url.compare(0, path.size(), path) == 0) {
            if (url.size() == path.size() || url[path.size()] == '/') {
                if (path.size() > bestLen) {
                    best = &server.locations[i];
                    bestLen = path.size();
                }
            }
        }
    }

    return best;
}

bool isMethodAllowd(const LocationConfig& loc, const std::string& method) {
    if (loc.methods.empty())
    {
        return (method == "GET");
    }
    for(size_t i = 0; i < loc.methods.size(); i++) {
        if (loc.methods[i] == method){
            return true;
        }
    }
    return false;
}

std::string resolvePath(const ServerConfig& server, const LocationConfig* location, const std::string& path) {
    
    std::string root;
    std::string relativePath = path;

    if (location && !location->root.empty()) {
        root = location->root;

        if (path.find(location->path) == 0)
            relativePath = path.substr(location->path.length());
    }
    else
        root = server.root;

    if (!root.empty() && root[root.size() - 1] == '/' && !relativePath.empty() && relativePath[0] == '/')
        relativePath = relativePath.substr(1);
    else if (!root.empty() && root[root.size() - 1] != '/' && !relativePath.empty() && relativePath[0] != '/')
        root += '/';

    std::string full = root + relativePath;
    return full;
}

bool isCGI(const std::string& path) {

    size_t queryPos = path.find('?');
    std::string actualPath = path.substr(0, queryPos);

    size_t dot = actualPath.rfind('.');
    if (dot == std::string::npos){
        return false;
    }
    std::string ext = actualPath.substr(dot);
    return (ext == ".php" || ext == ".py");
}


RouteResult RouteResult::routeRequest(const HttpRequest& request, ClientState &cs) {

    
    const LocationConfig* location = findLocation(cs.config, request.path);
    
    if (location && location->has_return) {
        
        return RouteResult(ROUTE_REDIRECT, location->return_url, location->return_code);
    }
    
    if (location && !isMethodAllowd(*location, request.method)) {
        return RouteResult(ROUTE_ERROR, "", 405);
    }
    
    std::string fullpath = resolvePath(cs.config, location, request.path);
    
    RouteResult result(ROUTE_STATIC_FILE, fullpath, 200);

    
    if (location) {
        result.autoindex = location->autoindex;
        
        if (!location->index_files.empty())
            result.index_files = location->index_files;
        else
            result.index_files = cs.config.index_files;
        
        if (!location->root.empty())
            result.root = location->root;
        else
            result.root = cs.config.root;
        if (location->has_client_max_body_size) {
            result.client_max_body_size = location->client_max_body_size;
        }
        else
            result.client_max_body_size = cs.config.client_max_body_size;
        
    } else {
        result.autoindex = false;
        result.index_files = cs.config.index_files;
        result.root = cs.config.root;
        result.client_max_body_size = cs.config.client_max_body_size;
    }
    if (isCGI(fullpath)) {
        result.type = ROUTE_CGI;
        result.path = fullpath;
        return result;
    }
    
    if (request.method == "POST") {
        result.type = ROUTE_STATIC_FILE;
        result.path = fullpath;
        return result; 
    }
    
    struct stat st;
    if (stat(fullpath.c_str(), &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            result.type = ROUTE_DIRECTORY;
            result.path = fullpath;

        } else {
            result.type = ROUTE_STATIC_FILE;
            result.path = fullpath;
        }
        return result; 
    }
    if (fullpath.find("..") != std::string::npos)
    {
        result.type = ROUTE_ERROR;
        result.statusCode = 403;
        return result; 
    }
    result.type = ROUTE_ERROR;
    result.statusCode = 404;
    return result; 
}
