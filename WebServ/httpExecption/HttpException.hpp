#pragma once 


#include <string>
#include <exception>
#include ".././Response/HttpResponse.hpp"
#include ".././Config/ServerConfig.hpp"
#include ".././server/server.hpp"
#include ".././Request/HttpRequest.hpp"

struct ClientState;

class HttpRequest;


class HttpException : public std::exception {

    public:
        int statuscode;
        std::string message;
        HttpException(int code , const std::string &mes): statuscode(code), message(mes) {}
        virtual const char* what() const throw(){
            return message.c_str();
        }
        virtual ~HttpException() throw() {}
};

HttpResponse buildErrorResponse(const HttpException &e, ClientState &cs, const HttpRequest &req);

