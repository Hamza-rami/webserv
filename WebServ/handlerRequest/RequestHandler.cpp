#include "RequestHandler.hpp"
#include ".././Config/router.hpp"
#include ".././Config/CgiHandler.hpp"
#include ".././server/server.hpp"

#include <fstream>
#include <sys/stat.h>
#include <cstdio> 
#include <sstream>
#include <dirent.h>
#include <cstdlib>

std::string RequestHandler::to_str(long long a)
{
    std::ostringstream oss;
    oss << a;
    return oss.str();
}

std::string RequestHandler::to_str(size_t n)
{
    std::ostringstream oss;
    oss << n;
    return oss.str();
}

std::string RequestHandler::to_str(int n)
{
    std::ostringstream oss;
    oss << n;
    return oss.str();
}

std::string RequestHandler::getMimeType(const std::string &path){

    if (path.find(".html") != std::string::npos)
        return ("text/html");
    if (path.find(".css") != std::string::npos)
        return ("text/css");
    if (path.find(".js") != std::string::npos)
        return ("application/javascript");
    if (path.find(".png") != std::string::npos)
        return ("image/png");
    if (path.find(".jpeg") != std::string::npos)
        return ("image/jpeg");
    if (path.find(".jpg") != std::string::npos)
        return ("image/jpg");
    if (path.find(".gif") != std::string::npos)
        return ("image/gif");
    if (path.find(".txt") != std::string::npos)
        return ("text/plain");
    if (path.find(".pdf") != std::string::npos)
        return ("application/pdf");
    if (path.find(".json") != std::string::npos)
        return ("application/json");
    if (path.find(".mp4") != std::string::npos) 
        return ("video/mp4");
    return ("application/octet-stream");
}

std::string RequestHandler::urldecoded(std::string input){

    std::string decoded = "";
    
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '%' && i + 2 < input.size()) {
            char hex[3] = {input[i + 1], input[i + 2], '\0'};
            char decodedChar = (char)(strtol(hex, NULL, 16));
            decoded += decodedChar;
            i += 2;
        } else if (input[i] == '+') {
            decoded += ' ';
        } else {
            decoded += input[i];
        }
    }
    
    return decoded;
}



bool isDirectory(const std::string& path){

    struct stat info; 

    if (stat(path.c_str(), &info) != 0)
        return (false);
    return (S_ISDIR(info.st_mode));
}

bool isFile(const std::string &path){

    struct stat info; 

    if (stat(path.c_str(), &info) != 0)
        return (false);
    return (S_ISREG(info.st_mode));
}

std::string generateautoIndex(const std::string path, const std::string reqPath){

    DIR* dir = opendir(path.c_str());

    if (!dir)
        return ("");
    
    std::stringstream html;

    html << "<html>";
    html << "<head><title>Index of " << reqPath << "</title></head>";
    html << "<body>";
    html << "<h1>Index of " << reqPath << "</h1>";
    html << "<ul>";

    struct dirent *entry;
    
    while ((entry = readdir(dir)) != NULL)
    {
        std::string name = entry->d_name;
        if (name == "." || name == "..")
            continue;

        html << "<li><a href=\"";

        if (reqPath[reqPath.size() - 1] != '/')
            html << reqPath << "/";
        else
            html << reqPath;

        html << name << "\">" << name << "</a></li>";
    }
    
    html << "</ul></body></html>";

    closedir(dir);
    return html.str();
}

void RequestHandler::handleGet(const HttpRequest &req, ClientState &cs, RouteResult &route){

    std::string path = urldecoded(route.path);

    if (req.path.find("..") != std::string::npos){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(403, "Forbidden");    
    }
    
    if (isDirectory(path)){
        bool foundIndex = false;
        for (size_t i = 0; i < route.index_files.size(); i++)
        {
            std::string indexpath = path;
            if (indexpath[indexpath.size() - 1] != '/')
                indexpath += '/';
            indexpath += route.index_files[i];
            if (isFile(indexpath) && (access(indexpath.c_str(), R_OK) == 0)){
                foundIndex = true;
                path = indexpath;
                if (path.find("/cgi-bin/") != std::string::npos){
                    route.path = path;
                    return(RequestHandler::handleCGI(req, route, cs));
                }
                break;
            }
        }
        if(!foundIndex){
            if(route.autoindex){
                HttpResponse res;
                res.version = "HTTP/1.0";
                res.code = 200;
                cs.statusCode = 200;
                res.body = generateautoIndex(path, req.path);

                res.headers["Content-Type"] = "text/html";
                res.headers["Connection"] = "close";
                res.headers["Set-Cookie"] = cs.setcookie;
                if (req.session)
                    res.headers["visits"] = to_str(req.session->visits);    
                res.headers["Content-Length"] = to_str(res.body.size());
                std::string res1 = res.toString();
                write(cs.response_fd, res1.c_str(), res1.size());
                close(cs.response_fd);
                return;
            }
            else{
                close(cs.response_fd);
                cs.response_fd = -1;
                throw HttpException(403, "Forbidden");
            }
        }
    }

    if (!isFile(path)){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(404, "Not Found");
    }
    
    if (access(path.c_str(), R_OK) != 0){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(403, "Forbidden");
    }

    int file  = open(path.c_str(), O_RDONLY, 0644);

    if (file < 0){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(404, "Not Found");
    }
    HttpResponse res;
    
    res.version = "HTTP/1.0";
    res.code = 200;
    cs.statusCode = 200;
    
    res.headers["Content-Type"] = getMimeType(path);
    res.headers["Connection"] = "close";
    res.headers["Set-Cookie"] = cs.setcookie;
    struct stat st;
    if (stat(path.c_str(), &st) == -1)
    {
        close(file);
        throw HttpException(500, "Stat error");
    }
    res.headers["Content-Length"] = to_str((long long)(st.st_size));
    if (req.session)
        res.headers["visits"] = to_str(req.session->visits);

    std::string res1 = res.toString();
    write(cs.response_fd, res1.c_str(), res1.size());

    ssize_t bytread;
    char buffer[1024];
    while ((bytread = read(file, buffer, sizeof(buffer))) > 0)
        write(cs.response_fd, buffer, bytread);
    close(file);
}



std::string extractFilename(const std::string& body)
{
    size_t pos = body.find("filename=\"");
    if (pos == std::string::npos)
        return "";

    pos += 10;
    size_t end = body.find("\"", pos);
    if (end == std::string::npos)
        return "";
    std::string filename = body.substr(pos, end - pos);
    std::string decoded;

    decoded = RequestHandler::urldecoded(filename);
    
    return (decoded);
}

std::string extractBoundary(const std::string& contentType)
{
    size_t pos = contentType.find("boundary=");
    if (pos == std::string::npos)
        return "";

    return "--" + contentType.substr(pos + 9);
}

std::string extractFilenamePart(const std::string& body, size_t filepart)
{
    size_t pos = body.find("filename=\"", filepart);
    if (pos == std::string::npos)
        return "";

    pos += 10;
    size_t end = body.find("\"", pos);
    if (end == std::string::npos)
        return "";
    std::string filename = body.substr(pos, end - pos);
    std::string decoded;

    decoded = RequestHandler::urldecoded(filename);
    
    return (decoded);
}

size_t stringToSizet(const std::string &s){

    size_t res = 0;

    for (size_t i = 0; i < s.size(); i++)
    {
        char c = s[i];
        if (c < '0' || c > '9')
            return (0);
        res = res * 10 + (c - '0');
    }
    return (res);
}


void RequestHandler::handlePost(const HttpRequest &req, ClientState &cs, RouteResult &route)
{
    int fd = open(req.body.c_str(), O_RDONLY);
    if (fd < 0){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(500, "Internal Server Error");
    }

    std::map<std::string, std::string>::const_iterator it = req.headers.find("content-length");
    if (it == req.headers.end()){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(411, "Length Required");
    }

    size_t contentLength = stringToSizet(it->second);

    size_t limit = route.client_max_body_size ? route.client_max_body_size : cs.config.client_max_body_size;

    
    if (cs.body_received > (long long)limit)
    {   
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(413, "Payload Too Large");
    }

    if (cs.body_received != (long long)contentLength){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(400, "Bad Request: Body size mismatch");
    }

    if (req.path.find("..") != std::string::npos){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(403, "Forbidden");
    }

    std::string decodedurl = urldecoded(req.path);
    std::string path = cs.config.root + decodedurl;

    if (isDirectory(path))
    {
        if (!path.empty() && path[path.size() - 1] != '/')
            path += '/';
    }

    std::string contentType = req.headers.count("content-type") ? req.headers.at("content-type") : "";
    bool isMultipart = contentType.find("multipart/form-data") != std::string::npos;


    if (!isMultipart)
    {
        char c;
        std::string last4;

        while (read(fd, &c, 1) == 1)
        {
            last4 += c;

            if (last4.size() > 4)
                last4.erase(0, 1);

            if (last4 == "\r\n\r\n")
                break;
        }
    }
    std::string boundary;
    if (isMultipart)
        boundary = extractBoundary(contentType);

    char buffer[65536];
    ssize_t bytes;
    size_t total = 0;

    std::string tmp;
    std::ofstream currentFile;
    bool writingFile = false;
    std::string filename;

    int filesSaved = 0;

    while ((bytes = read(fd, buffer, sizeof(buffer))) > 0)
    {
        total += bytes;

        tmp.append(buffer, bytes);

        while (true)
        {
            if (isMultipart)
            {
                if (!writingFile)
                {
                    size_t fpos = tmp.find("filename=\"");
                    if (fpos == std::string::npos)
                        break;

                    filename = extractFilenamePart(tmp, fpos);
                    if (filename.empty())
                        break;

                    std::string fullpath = path + filename;

                    currentFile.open(fullpath.c_str(), std::ios::binary);
                    if (!currentFile){
                        close(cs.response_fd);
                        cs.response_fd = -1;
                        throw HttpException(500, "Internal Server Error");
                    }

                    size_t dataStart = tmp.find("\r\n\r\n", fpos);
                    if (dataStart == std::string::npos)
                        break;

                    dataStart += 4;
                    tmp.erase(0, dataStart);
                    writingFile = true;
                    filesSaved++;
                }

                size_t bend = tmp.find("\r\n" + boundary);
                if (bend != std::string::npos)
                {
                    currentFile.write(tmp.data(), bend);
                    currentFile.close();
                    writingFile = false;

                    tmp.erase(0, bend + boundary.size() + 2);
                }
                else
                {
                    if (tmp.size() > boundary.size())
                    {
                        currentFile.write(tmp.data(), tmp.size() - boundary.size());
                        tmp.erase(0, tmp.size() - boundary.size());
                    }
                    break;
                }
            }
            else
            {
                std::ofstream file(path.c_str(), std::ios::binary | std::ios::app);
                if (!file){
                    close(cs.response_fd);
                    cs.response_fd = -1;
                    throw HttpException(500, "Internal Server Error");
                }

                std::string input = urldecoded(tmp);
                file.write(input.data(), input.size());
                tmp.clear();
                filesSaved = 1;
                break;
            }
        }
    }

    close(fd);

    HttpResponse res;
    res.version = "HTTP/1.0";
    res.code = 201;
    cs.statusCode = 201;
    res.body = "Successfully uploaded " + to_str(filesSaved) + " file(s).\n";

    res.headers["Content-Type"] = "text/plain";
    res.headers["Content-Length"] = to_str(res.body.size());
    res.headers["Connection"] = "close";
    res.headers["Set-Cookie"] = cs.setcookie;
    if (req.session)
        res.headers["visits"] = to_str(req.session->visits);
    std::string resStr = res.toString();
    write(cs.response_fd, resStr.c_str(), resStr.size());
    close(cs.response_fd);
}


void RequestHandler::handleDelete(const HttpRequest &req, ClientState &cs){

    if (req.path.find("..") != std::string::npos)
    {
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(403, "Forbidden");
    }
    
    std::string decodedurl = urldecoded(req.path);
    std::string path = cs.config.root + decodedurl;


    if (!isFile(path)){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(404, "Not Found");
    }
    if (std::remove(path.c_str()) != 0){
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(403, "Forbidden");
    }
    
    HttpResponse res;

    res.version = "HTTP/1.0";
    res.code = 200;
    cs.statusCode = 200;
    res.body = "File deleted\n";
    res.headers["Content-Type"] = "text/plain";
    std::stringstream ss;
    ss << res.body.size();
    res.headers["Content-Length"] = ss.str();
    res.headers["Connection"] = "close";
    res.headers["Set-Cookie"] = cs.setcookie;
    if (req.session)
        res.headers["visits"] = to_str(req.session->visits);
    std::string res1 = res.toString();
    write(cs.response_fd, res1.c_str(), res1.size());
    close(cs.response_fd);
}


void RequestHandler::handleRedirect(const HttpRequest &req, const RouteResult &route, ClientState &cs){

    HttpResponse res;
    std::stringstream body;

    res.version  = "HTTP/1.0";
    res.code = route.statusCode;
    cs.statusCode = route.statusCode;
    
    body << "<html>\n"
         << "<head><title>301 Moved Permanently</title></head>\n"
         << "<body>\n"
         << "<center><h1>" << route.statusCode  << "Moved Permanently" << "</h1></center>\n"
         << "<hr><center>WebServ/1.0</center>\n"
         << "</body>\n"
         << "</html>\n";
    res.body = body.str();
    std::stringstream len;
    len << res.body.size();
    res.headers["Location"] = route.path;
    res.headers["Content-Type"] = "text/html";
    res.headers["Content-Length"] = len.str();
    res.headers["Set-Cookie"] = cs.setcookie;
    if (req.session)
        res.headers["visits"] = to_str(req.session->visits);
    res.headers["Connection"] = "close";
    std::string res1 =  res.toString();
    write(cs.response_fd, res1.c_str(), res1.size());
    close(cs.response_fd);
}

void RequestHandler::handleCGI(const HttpRequest &req, const RouteResult &route, ClientState &cs){

    HttpResponse res;
    CgiHandler exe(req, route.path);
    std::string fullCgiOutput = exe.execute();
    if (fullCgiOutput.empty())
        throw HttpException(502, "Bad Gateway");
    size_t delimiter = fullCgiOutput.find("\r\n\r\n");
    int offset = 4;
    if (delimiter == std::string::npos){
        delimiter = fullCgiOutput.find("\n\n");
        offset = 2;
    }
    if (delimiter != std::string::npos){

        std::string headerPart = fullCgiOutput.substr(0, delimiter);
        std::stringstream ss(headerPart);
        std::string line;

        while (std::getline(ss, line))
        {
            size_t colon  = line.find(':');
            if (colon != std::string::npos)
            {
                std::string key = line.substr(0, colon);
                std::string value = line.substr(colon + 1);

                value.erase(0, value.find_first_not_of(" "));
                res.headers[key] = value;
            }
        }
        res.body = fullCgiOutput.substr(delimiter + offset);
    }
    else{
        res.body = fullCgiOutput;
    }
    res.version = "HTTP/1.0";

    if (res.headers.count("Status")) {
        res.code = std::atoi(res.headers["Status"].c_str());
    } 
    else 
    {
        res.code = 200;
        res.statusCode = "OK";
        cs.statusCode = 200;
    }
    if (res.headers.find("Content-Type") == res.headers.end() && 
        res.headers.find("content-type") == res.headers.end()) {
        res.headers["Content-Type"] = "text/html";
    }
    
    std::stringstream len;
    len << res.body.size();
    res.headers["Content-Length"] = len.str();
    res.headers["Connection"] = "close";
    res.headers["Set-Cookie"] = cs.setcookie;
    if (req.session)
        res.headers["visits"] = to_str(req.session->visits);
    std::string res1 =  res.toString();
    write(cs.response_fd, res1.c_str(), res1.size());
    close(cs.response_fd);
}

void RequestHandler::handleRequest(const HttpRequest &req, ClientState &cs){

    RouteResult router;
    RouteResult route = router.routeRequest(req, cs);

    if (route.type == ROUTE_ERROR)
    {
        close(cs.response_fd);
        cs.response_fd = -1;
        throw HttpException(route.statusCode, "Error"); 
    }
    if (route.type == ROUTE_CGI)
        return(handleCGI(req, route, cs));
    if (route.type == ROUTE_REDIRECT)
        return (handleRedirect(req, route, cs));
    if (req.method == "GET")
        return handleGet(req, cs, route);
    if (req.method == "POST")
        return (handlePost(req, cs, route));
    if (req.method == "DELETE")
        return (handleDelete(req, cs));
        
    throw HttpException(405, "Method Not Allowed");
}

