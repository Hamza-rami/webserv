#include "HttpException.hpp"
#include <sstream>
#include ".././Response/HttpResponse.hpp"
#include ".././handlerRequest/RequestHandler.hpp"
#include <sys/stat.h>
#include <fstream>


std::string ErrorCustomBuild(int code){

    if (code == 400) return "Your browser sent a request that this server could not understand.";
    if (code == 403) return "You do not have permission to access this resource";
    if (code == 404) return "The requested resource could not be found on this server.";
    if (code == 405) return "The request method is not allowed for the requested resource.";
    if (code == 413) return "The request entity is larger than the server is willing or able to process.";
    if (code == 411) return "The request requires a valid Content-Length header.";
    if (code == 500) return "The server encountered an unexpected condition that prevented it from fulfilling the request.";
    if (code == 502) return "The server received an invalid response from the upstream CGI process.";
    if (code == 504) return "Script timed out before returning data";
    return ("Unknown");
}

HttpResponse buildDefaultErrorPage(const HttpException &e, const HttpRequest &req, ClientState &cs){

    HttpResponse res;
    std::stringstream body;

    res.version = "HTTP/1.0";
    res.code  = e.statuscode;
    res.statusCode = e.message;
    
    body << "<html>\n"
         << "<head><title>"
         << e.statuscode << " " << e.message
         << "</title></head>\n"
         << "<body>\n"
         << "<h1>" << e.statuscode << " " << e.message << "</h1>\n"
         << "<p>" << ErrorCustomBuild(e.statuscode) << "</p>\n"
         << "</body>\n"
         << "</html>\n";
    res.body = body.str();
    std::stringstream len;
    len << res.body.size();

    res.headers["Content-Type"] = "text/html";
    res.headers["Content-Length"] = len.str();
    if (req.session)
        res.headers["visits"] = RequestHandler::to_str(req.session->visits);
    res.headers["Set-Cookie"] = cs.setcookie;
    res.headers["Connection"] = "close";
    
    return (res);

}

HttpResponse buildErrorResponseFromFile(const HttpException &e, const std::string path, const HttpRequest &req, ClientState &cs){

    HttpResponse res;
    std::stringstream body;

    res.version = "HTTP/1.0";
    res.code  = e.statuscode;
    res.statusCode = e.message;

    std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
    if (!file){
        return (buildDefaultErrorPage(e, req, cs));
    }
    body << file.rdbuf();
    res.body = body.str();
    std::stringstream len;
    len << res.body.size();

    res.headers["Content-Type"] = "text/html";
    res.headers["Content-Length"] = len.str();
    if (req.session)
        res.headers["visits"] = RequestHandler::to_str(req.session->visits);
    res.headers["Set-Cookie"] = cs.setcookie;
    res.headers["Connection"] = "close";
    
    return (res);

}

HttpResponse buildErrorResponse(const HttpException &e, ClientState &cs, const HttpRequest &req){

    std::map<int, std::string>::const_iterator it = cs.config.error_pages.find(e.statuscode);
    
    if (it != cs.config.error_pages.end())
    {
        std::string path = cs.config.root + it->second;                       
        if (isFile(path))
            return buildErrorResponseFromFile(e, path, req, cs);
    }
    return buildDefaultErrorPage(e, req, cs);
}