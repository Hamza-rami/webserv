#include "HttpResponse.hpp"
#include ".././Session_cookies/SessionManager.hpp"
#include <map>



std::string reasonphrase(int code){

    if (code == 200) return "OK" ;
    if (code == 301) return "Moved Permanently";
    if (code == 201) return "Created";
    if (code == 400) return "Bad Request";
    if (code == 404) return "Not Found";
    if (code == 403) return "Forbidden";
    if (code == 413) return "Payload Too Large";
    if (code == 411) return "Length Required";
    if (code == 405) return "Method Not Allowed";
    if (code == 500) return "Internal Server Error";
    if (code == 502) return "Bad Gateway";
    if (code == 504) return "Gateway timeout";
    return ("Unknown");
}




std::string HttpResponse::toString() const {

    std::ostringstream response;

    response << version << " " << code << " " << reasonphrase(code) << "\r\n" ;

    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); it++)
    {
        response << it->first << ": " << it->second << "\r\n";
    }

    response << "\r\n";

    response << body;

    return (response.str());
    

}