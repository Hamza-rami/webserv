#include "server.hpp"

int main(int ac, char **av)
{
    if (ac != 2)
        return(1);
    ConfigParser prs;
    std::vector<ServerConfig> servers;
    signal(SIGPIPE, SIG_IGN);
    try
    {
        servers = prs.parse(av[1]);
    }
    catch(const std::exception& e)
    {
        std::cout << e.what() << '\n';
        return 1;
    }
    
    std::map<int, ServerConfig> servers_fd;
    SessionManager sessionManager;
    
    for (size_t i = 0; i < servers.size(); i++)
    {
        int fd = init_server_socket(servers[i]);
        if (fd == -1)
            continue;
        servers_fd[fd] = servers[i];
    }
    if (servers_fd.size() == 0)
        return 1;
    int epfd = epoll_create1(0);
    if (epfd < 0)
    {
        std::cout << "epoll_create1 failed\n";
        return 1;
    }
    for (std::map<int, ServerConfig>::iterator it= servers_fd.begin(); it != servers_fd.end(); it++)
    {
    
        epoll_event ev;
        std::memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = it->first;
        if (epoll_ctl(epfd, EPOLL_CTL_ADD, it->first, &ev) < 0)
        {
            std::cout << "epoll_ctl server failed\n";
            close(epfd);
            return 1;
        }
    }
    
    epoll_event events[1024];       
    std::map<int, ClientState>  client_states;
    time_t lastCleanup = 0;
    while (true)
    {
        int nfds = epoll_wait(epfd, events, 1024, 1000);
        if (nfds < 0)
        {
            if (errno == EINTR)
                continue;
            std::cout << "epoll_wait failed\n";
            break;
        }
        for (int i = 0; i < nfds; i++)
        {
            if (servers_fd.count(events[i].data.fd))
            {
                handleAccept(epfd, events[i].data.fd, client_states, servers_fd);
            }
            else if (events[i].events & (EPOLLHUP | EPOLLERR))
            {
                closeClient(epfd, events[i].data.fd, client_states, "");
                continue;
            }
            else if(events[i].events & EPOLLIN)
            {
					handleRead(epfd, events[i].data.fd, client_states, sessionManager);
            }
            else
            {
                handle_write(epfd, events[i].data.fd, client_states);
            }
        }
        handleTimeouts(epfd, client_states, 60);
        
        time_t now = std::time(NULL);
        if (now - lastCleanup > 5){

            sessionManager.cleanExpiredSessions();
            lastCleanup = now;
        }

    }
    return 0;
}