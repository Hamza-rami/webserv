#include "server.hpp"

void closeClient(int epfd, int client_fd, std::map<int, ClientState> &client_states, const std::string &reason)
{
    epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, NULL);
    close(client_fd);
    if (client_states[client_fd].file_fd > 0)
        close(client_states[client_fd].file_fd);
    if (client_states[client_fd].response_fd > 0)
        close(client_states[client_fd].response_fd);
    std::remove(client_states[client_fd].file_path.c_str());
    std::remove(client_states[client_fd].response_path.c_str());
    client_states.erase(client_fd);
    if (!reason.empty()) 
        std::cout << reason << "\n";
}

int init_server_socket(const ServerConfig& server)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        std::cout << "socket failed " << server.host << ":" << server.listen << std::endl;
        return -1;
    }

    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
    {
        std::cout << "fcntl failed "<< server.host << ":" << server.listen << std::endl;;
        close(fd);
        return -1;
    }

    struct addrinfo hints, *res;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(server.host.c_str(),
                    RequestHandler::to_str(server.listen).c_str(),
                    &hints, &res) != 0)
    {
        std::cout << "getaddrinfo failed "<< server.host << ":" << server.listen << std::endl;
        close(fd);
        return -1;
    }

    if (bind(fd, res->ai_addr, res->ai_addrlen) < 0)
    {
        std::cout << "bind failed on server "<< server.host << ":" << server.listen << std::endl;
        freeaddrinfo(res);
        close(fd);
        return -1;
    }

    freeaddrinfo(res);

    if (listen(fd, SOMAXCONN) < 0)
    {
        std::cout << "listen failed "<< server.host << ":" << server.listen << std::endl;
        close(fd);
        return -1;
    }

    std::cout << "\033[1;32m" << "Server listening on http://" << server.host << ":" << server.listen << "\033[0m" << std::endl;

    return fd;
}

void handleTimeouts(int epfd,  std::map<int, ClientState>  &client_states, int TIMEOUT)
{
    time_t now = std::time(NULL);

    for (std::map<int, ClientState>::iterator it = client_states.begin();
         it != client_states.end(); )
    {
        if (now - it->second.last_activity >= TIMEOUT)
        {
            // printf("timeout\n");
            int fd = it->first;
            ++it;
            closeClient(epfd, fd, client_states, "");
        }
        else
            ++it;
    }
}

void handleAccept(int epfd, int server_fd, std::map<int, ClientState>  &client_states, std::map<int, ServerConfig> &servers_fd)
{
    
    while (true)
    {
        int client_fd = accept(server_fd, NULL, NULL);
        

        
        
        if (client_fd < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            std::cout << "accept failed\n";
            break;
        }

        if (fcntl(client_fd, F_SETFL, O_NONBLOCK) < 0)
        {
            std::cout << "fcntl client failed\n";
            close(client_fd);
            continue;
        }

        epoll_event ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = client_fd;

        if (epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &ev) < 0)
        {
            std::cout << "epoll_ctl client failed\n";
            close(client_fd);
            continue;
        }
        ClientState &cs = client_states[client_fd];
        cs.last_activity = std::time(NULL);
        cs.config = servers_fd[server_fd];
    }
}