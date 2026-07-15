#include "server.hpp"


void handle_write(int epfd, int client_fd, std::map<int, ClientState>  &client_states)
{
    if (client_states[client_fd].response_fd != -1)
    {
        if (!client_states[client_fd].write_buffer.empty())
        {
            ssize_t sent = write(client_fd, client_states[client_fd].write_buffer.c_str(), client_states[client_fd].write_buffer.size());
            if (sent < 0) 
            { 
                closeClient(epfd, client_fd, client_states, "");
                return; 
            }
            client_states[client_fd].client_sent += sent;
            client_states[client_fd].write_buffer = client_states[client_fd].write_buffer.substr(sent);
            if (client_states[client_fd].response_size == client_states[client_fd].client_sent)
                closeClient(epfd, client_fd, client_states, "");
            return;
        }
        char buffer[65536];
        ssize_t byteread;
        
        byteread = read(client_states[client_fd].response_fd, buffer, sizeof(buffer));
        if (byteread > 0)
        {
            ssize_t sent = write(client_fd, buffer, byteread); 
            if (sent < 0)
            {
                closeClient(epfd, client_fd, client_states, "");
                return;
            }
            client_states[client_fd].client_sent += sent;
            if (client_states[client_fd].response_size == client_states[client_fd].client_sent)
            {
                closeClient(epfd, client_fd, client_states, "");
                return;
            }
            if (byteread != sent)
            {
                client_states[client_fd].write_buffer.assign(buffer + sent, byteread - sent);
            }
        }
        else
        {
            closeClient(epfd, client_fd, client_states, "");
            return;
        }
    }
    else
    {
        ssize_t sent = write(client_fd, client_states[client_fd].response.c_str() + client_states[client_fd].client_sent, 
	    	client_states[client_fd].response.size() - client_states[client_fd].client_sent); 
        if (sent < 0)
        {
            closeClient(epfd, client_fd, client_states, "");
            return;
        }
        client_states[client_fd].client_sent += sent;
        if (client_states[client_fd].response.size() == client_states[client_fd].client_sent)
            closeClient(epfd, client_fd, client_states, "");
    }
}

void switchToWrite(int epfd, int client_fd)
{
    epoll_event ev;
    std::memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLOUT;
    ev.data.fd = client_fd;

    epoll_ctl(epfd, EPOLL_CTL_MOD, client_fd, &ev);
}