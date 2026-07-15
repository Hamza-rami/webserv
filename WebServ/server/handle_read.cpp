#include "server.hpp"

#define RESET   "\033[0m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define WHITE   "\033[1;37m"

void handleRead(int epfd, int client_fd,  std::map<int, ClientState>  &client_states, SessionManager &sessionManager)
{
    char buffer[65536];
    int bytes = read(client_fd, buffer, sizeof(buffer));
    ClientState &cs = client_states[client_fd];
    
    cs.last_activity = std::time(NULL);
    if  (bytes > 0)
    {
        if (!cs.headers_done)
        {
            cs.header_buf.append(buffer, bytes);

            size_t pos = cs.header_buf.find("\r\n\r\n");
            if (pos == std::string::npos)
            {
                if (cs.header_buf.size() > 8192)     
                {
                    cs.response = "HTTP/1.0 413 Payload Too Large\r\nContent-Type: text/html\r\nContent-Length: 54\r\nConnection: close\r\n\r\n<html><body><h1>413 Payload Too Large</h1></body></html>";
                    switchToWrite(epfd, client_fd);
                }
                return; 
            }

            cs.headers_done = true;

            cs.file_path = "/tmp/webserv_" + RequestHandler::to_str(client_fd);
            cs.file_fd = open(cs.file_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
            if (cs.file_fd == -1)
            {
                cs.response = "HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/html\r\nContent-Length: 54\r\nConnection: close\r\n\r\n<html><body><h1>500 Internal Server Error</h1></body></html>";
                switchToWrite(epfd, client_fd);
                return;
            }
            write(cs.file_fd, cs.header_buf.c_str(), cs.header_buf.size());
            size_t leftover = cs.header_buf.size() - (pos + 4);
            if (leftover > 0)
                cs.body_received += leftover;
            pos = cs.header_buf.find("Content-Length:");
            if (pos != std::string::npos)
            {
                size_t line_end = cs.header_buf.find("\r\n", pos);
                std::string len = cs.header_buf.substr(pos + 15, line_end - (pos + 15));
                std::stringstream ss(len);
                ss >> cs.content_length;
                if (ss.fail() || !ss.eof())
                {
                    cs.response = "HTTP/1.0 400 Bad Request\r\nContent-Type: text/html\r\nContent-Length: 54\r\nConnection: close\r\n\r\n<html><body><h1>400 Bad Request</h1></body></html>";
                    switchToWrite(epfd, client_fd);
                    return;                
                }
            }
        }
        else
        {
            write(cs.file_fd, buffer, bytes);
            cs.body_received += bytes;
        }
        if (cs.content_length == -1 || cs.body_received >= cs.content_length)
        {
            close(cs.file_fd);
            cs.file_fd = -1;
            processRequest(epfd, client_fd, cs, sessionManager);
        }
    }
    else
    {
        closeClient(epfd, client_fd,client_states, "");
    }
}

void printLog(const HttpRequest& req, HttpResponse &res,  ClientState &cs, const std::string& host) {

    std::string mColor = WHITE;
    (void)res;
    if (req.method == "GET") 
        mColor = BLUE;
    else if (req.method == "POST") 
        mColor = MAGENTA;
    else if (req.method == "DELETE") 
        mColor = CYAN;

    std::string sColor = RESET;
    if (cs.statusCode >= 400)      
        sColor = RED;    
    else if (cs.statusCode >= 300) 
        sColor = YELLOW; 
    else if (cs.statusCode >= 200) 
        sColor = GREEN;  

    std::string methodPart = mColor + "[" + (req.method.empty() ? "???" : req.method) + "]" + RESET;
    std::string pathPart   = WHITE + (req.path.empty() ? "/" : req.path) + RESET;
    std::string statusPart = sColor + "-> " + RequestHandler::to_str(cs.statusCode) + " " + reasonphrase(cs.statusCode) + RESET;
    std::string hostPart   = YELLOW + host + RESET;

    std::cout << std::left  << std::setw(20) << methodPart 
              << std::left  << std::setw(55) << pathPart 
              << std::left  << std::setw(35) << statusPart 
              << std::right << std::setw(20) << hostPart 
              << std::endl;
}


void printLogExecption(const HttpRequest& req, HttpResponse &res, const std::string& host) {

    std::string mColor = WHITE;
    if (req.method == "GET") 
        mColor = BLUE;
    else if (req.method == "POST") 
        mColor = MAGENTA;
    else if (req.method == "DELETE") 
        mColor = CYAN;

    std::string sColor = RESET;
    if (res.code >= 400)      
        sColor = RED;    
    else if (res.code >= 300) 
        sColor = YELLOW; 
    else if (res.code >= 200) 
        sColor = GREEN;  

    std::string methodPart = mColor + "[" + (req.method.empty() ? "???" : req.method) + "]" + RESET;
    std::string pathPart   = WHITE + (req.path.empty() ? "/" : req.path) + RESET;
    std::string statusPart = sColor + "-> " + RequestHandler::to_str(res.code) + " " + reasonphrase(res.code) + RESET;
    std::string hostPart   = YELLOW + host + RESET;

    std::cout << std::left  << std::setw(20) << methodPart 
              << std::left  << std::setw(55) << pathPart 
              << std::left  << std::setw(35) << statusPart 
              << std::right << std::setw(20) << hostPart 
              << std::endl;
}

void processRequest(int epfd, int client_fd,  ClientState &ClientState, SessionManager &sessionManager)
{


    HttpRequest request;
    try
    {
        HttpParser pars;
        HttpResponse response;
        RequestHandler handler;

        request = pars.parse(ClientState.file_path);

        sessionManager.attachSession(request, response);
        ClientState.setcookie = response.headers["Set-Cookie"];
        if (request.session)
            request.session->visits++;
        ClientState.response_path = "/tmp/webserv_response_" + RequestHandler::to_str(client_fd);
        ClientState.response_fd = open(ClientState.response_path.c_str(), O_CREAT | O_RDWR | O_TRUNC , 0644);
        
        if (ClientState.response_fd < 0)
            throw HttpException(500, "Internal Server Error");

        handler.handleRequest(request, ClientState);

        ClientState.last_activity = std::time(NULL);
        
        ClientState.response_fd  = open(ClientState.response_path.c_str(), O_RDONLY, 0644);
        
        if (ClientState.response_fd < 0)
            throw HttpException(500, "Internal Server Error");
        struct stat st;
        if (stat(ClientState.response_path.c_str(), &st) == -1)
        {
            close(ClientState.response_fd );
            throw HttpException(500, "Internal Server Error");
        }
        ClientState.response_size = st.st_size;
        ClientState.client_sent = 0;

        switchToWrite(epfd, client_fd);
        printLog(request, response, ClientState, ClientState.config.host);
    }
    catch (const HttpException& e)
    {
        close(ClientState.response_fd);
        ClientState.response_fd = -1;
        HttpResponse res = buildErrorResponse(e, ClientState, request);

        ClientState.response = res.toString();
        ClientState.client_sent = 0;

        switchToWrite(epfd, client_fd);
        printLogExecption(request, res, ClientState.config.host);
    }
}