# Concurrent HTTP Server

A C++98 HTTP server built at 1337 using Linux epoll and non-blocking sockets.

## Architecture and features

The event loop manages active connections. The request, configuration and routing code handles static files and CGI. Team members split work across socket handling, HTTP handling, and configuration and CGI.

## Build and use

Use Linux, a C++ compiler and Make. Run from `WebServ/` so relative paths resolve:

```bash
cd WebServ
make
./webServ Config/config.conf
```

With the stock configuration, try `curl -i http://127.0.0.1:8080/` from another terminal.
## Credits

Built at 1337 by abouabba, yhajji and hrami.
