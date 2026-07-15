#pragma once

#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netdb.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include <iomanip>
#include <sstream>
#include <map>
#include <ctime>
#include ".././handlerRequest/RequestHandler.hpp"
#include ".././Request/HttpRequest.hpp"
#include ".././Response/HttpResponse.hpp"
#include ".././Request/HttpParser.hpp"
#include ".././httpExecption/HttpException.hpp"
#include ".././Config/ConfigParser.hpp"
#include ".././Config/ServerConfig.hpp"
#include ".././Session_cookies/SessionManager.hpp"
#include <sys/stat.h>

class SessionManager;

struct ClientState {
    std::string   header_buf;      
    bool          headers_done;
    long long     content_length;
    long long     body_received;
    int           file_fd;
    time_t        last_activity;
    ServerConfig  config;
    std::string   file_path;
    std::string   response;
    std::string   setcookie;
    std::string   response_path;
    size_t        client_sent;
    int           response_fd;
    size_t        response_size;
    std::string    write_buffer;
    int             statusCode;
    std::string     statusMessage;
    ClientState() : headers_done(false), content_length(-1),
                body_received(0), file_fd(-1), last_activity(std::time(NULL)),
                client_sent(0), response_fd(-1), response_size(0){}
};


int init_server_socket(const ServerConfig& server);
void closeClient(int epfd, int client_fd, std::map<int, ClientState> &client_states, const std::string &reason);
void handleTimeouts(int epfd, std::map<int, ClientState>  &client_states, int TIMEOUT);
void handleRead(int epfd, int client_fd,  std::map<int, ClientState>  &client_states, SessionManager &sessionManager);
void processRequest(int epfd, int client_fd, ClientState &client_states, SessionManager &sessionManager);
void handleAccept(int epfd, int server_fd, std::map<int, ClientState>  &client_states, std::map<int, ServerConfig> &servers_fd);
void handle_write(int epfd, int client_fd, std::map<int, ClientState> &client_states);
void switchToWrite(int epfd, int client_fd);