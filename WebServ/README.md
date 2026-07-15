*This project has been created as part of the 42 curriculum by abouabba,
yhajji, hrami*

## Description

Webserv is a fully custom HTTP/1.0 server written in C++98. It
replicates core behaviors of real-world web servers like Nginx by
handling networking, HTTP parsing, and process management at a low
level.

The server uses an event-driven architecture with epoll to efficiently
manage multiple clients and provides full control over each connection
through a custom state system.

## Architecture Overview

The server uses a single ClientState per connection to manage: - Request
parsing - Headers and body - File descriptors - Response generation

Key design choices: - Streaming instead of buffering - Manual HTTP
parsing - Process-based CGI execution using fork/execve

## Features

-   Non-blocking I/O with epoll
-   Multiple clients support
-   HTTP methods: GET, POST, DELETE
-   Chunked transfer decoding
-   File uploads (multipart/form-data)
-   Static file serving
-   CGI execution (PHP, Python)

## Instructions
    ### Requirements

    - Linux environment
    - C++ compiler (g++)
    - Make
    - Optional (for CGI):
    - PHP-CGI or Python installed

### Compilation

make

### Run

./webserv \[configuration_file\]

### Example

./webserv config/default.conf

## Usage Examples

GET: curl http://localhost:8080/

POST: curl -X POST http://localhost:8080/upload -F "file=@test.txt"

DELETE: curl -X DELETE http://localhost:8080/file.txt

CGI: curl http://localhost:8080/cgi-bin/test.py

## Configuration

Example: server { listen 8080; server_name localhost;

    location / {
        methods GET POST;
        root ./tmp/www;
        autoindex on;
        client_max_body_size 100G;
        index index.html;
    }

    location /cgi-bin {
        methods GET POST ;
        root ./tmp/www/cgi-bin;
        autoindex on;
    }

}

## Resources

-   https://www.rfc-editor.org/rfc/rfc1945.html
-   https://man7.org/linux/man-pages/man7/epoll.7.html
-   https://web.stanford.edu/class/cs110/lectures/cs110-win2122-lecture-5.pdf
-   https://web.stanford.edu/class/archive/cs/cs110/cs110.1196/static/lectures/06-Execvp-Pipes-and-Interprocess-Communication/lecture-06-execvp-pipes-interprocess-communication.pdf

## AI Usage

AI was used as a learning and debugging tool: - Understanding epoll,
HTTP, and CGI - Debugging parsing and file descriptor issues - Exploring
design decisions

All code was written and understood by the authors.


## Features

- **Networking**
  - Non-blocking I/O with epoll (concurrent client handling)
  - Multiple servers support (from config)
  - Connection timeouts and idle client cleanup                                                                                                                                                                                                                                                                                                                                  

- **HTTP Protocol**
  - Full HTTP/1.0 support
  - GET, POST, DELETE methods
  - Multipart form-data file uploads (streaming)
  - Chunked transfer encoding
  - Header parsing with validation

- **Static Content**
  - Serve static files (HTML, CSS, JS, images, etc.)
  - Directory listing with autoindex
  - MIME type detection
  - URL decoding and path validation

- **Dynamic Content**
  - CGI execution (fork/execve)
  - PHP, Python script support
  - Custom error pages

- **Session Management**
  - Session cookies (HttpOnly)
  - Automatic session cleanup on timeout

- **Robustness**
  - Signal handling (SIGPIPE)
  - Memory-efficient streaming uploads
  - Client buffer overflow protection

## Authors

-   abouabba
-   yhajji
-   hrami
