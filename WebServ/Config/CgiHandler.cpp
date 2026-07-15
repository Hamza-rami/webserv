#include "CgiHandler.hpp"



CgiHandler::CgiHandler(const HttpRequest& request, const std::string& scriptPath)
    : request(request), scriptPath(scriptPath) {}
    
void CgiHandler::buildEnv() {
        
    env["REQUEST_METHOD"] = request.method;
    env["SERVER_PROTOCOL"] = request.version;
    env["GATEWAY_INTERFACE"] = "CGI/1.1";
    env["REDIRECT_STATUS"] = "200";
    env["SERVER_NAME"] = "webserv";
        
    std::string cleanPath = request.path;

    size_t pos = cleanPath.find('?');

    if (pos != std::string::npos) {
        env["QUERY_STRING"] = cleanPath.substr(pos + 1);

        cleanPath = cleanPath.substr(0, pos);

        size_t pos2 = scriptPath.find('?');
        if (pos2 != std::string::npos)
            scriptPath = scriptPath.substr(0, pos2);

    } else {
        env["QUERY_STRING"] = "";
    }

    env["SCRIPT_FILENAME"] = scriptPath;

    if (request.headers.count("content-length"))
        env["CONTENT_LENGTH"] = request.headers.at("content-length");
    else
        env["CONTENT_LENGTH"] = "";

    if (request.headers.count("content-type"))
        env["CONTENT_TYPE"] = request.headers.at("content-type");
    else
        env["CONTENT_TYPE"] = "";
    if (request.headers.count("cookie"))
        env["HTTP_COOKIE"] = request.headers.at("cookie");
    else if (request.headers.count("Cookie"))
        env["HTTP_COOKIE"] = request.headers.at("Cookie");
    else
        env["HTTP_COOKIE"] = "";
}

std::vector<char*> CgiHandler::envToEnvpVector(std::vector<std::string>& storage) const {
    std::vector<char*> envp;

    storage.clear();

    for (std::map<std::string, std::string>::const_iterator it = env.begin();
         it != env.end(); ++it)
    {
        storage.push_back(it->first + "=" + it->second);
    }

    for (size_t i = 0; i < storage.size(); i++)
    {
        envp.push_back((char*)(storage[i].c_str()));
    }

    envp.push_back(NULL);

    return envp;
}



static void closePipes(int inPipe[2], int outPipe[2]) {
    close(inPipe[0]);
    close(inPipe[1]);

    close(outPipe[0]);
    close(outPipe[1]);
}

static void setupChildPipes(int inPipe[2], int outPipe[2]) {
    if (dup2(inPipe[0], STDIN_FILENO) == -1)
        _exit(1);

    if (dup2(outPipe[1], STDOUT_FILENO) == -1)
        _exit(1);

    if (dup2(outPipe[1], STDERR_FILENO) == -1)
        _exit(1);

    closePipes(inPipe, outPipe);
}

static void executeScript(const std::string& scriptPath, std::vector<char*>& envp) {
    char* argv[2];

    argv[0] = (char*)scriptPath.c_str();
    argv[1] = NULL;

    execve(argv[0], argv, envp.data());

    _exit(1);
}

static void writeAll(int fd, const std::string& data) {
    size_t total = 0;

    while (total < data.size())
    {
        ssize_t written = write(fd, data.c_str() + total, data.size() - total);

        if (written <= 0)
            break;

        total += written;
    }
}

static std::string extractBody(const std::string& raw) {
    size_t pos = raw.find("\r\n\r\n");

    if (pos == std::string::npos)
        return "";

    return raw.substr(pos + 4);
}

static std::string readRequestFile(const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY);

    if (fd < 0)
        throw HttpException(500, "open failed");

    std::string raw;
    char buffer[4096];
    ssize_t bytes;

    while ((bytes = read(fd, buffer, sizeof(buffer))) > 0)
        raw.append(buffer, bytes);

    close(fd);

    return raw;
}

void CgiHandler::handlePostBody(int inPipe[2]) {
    std::string raw;
    std::string body;

    raw = readRequestFile(request.body);

    body = extractBody(raw);

    if (body.empty())
        return;

    writeAll(inPipe[1], body);
}

void CgiHandler::setupParentPipes(int inPipe[2], int outPipe[2]) {
    close(inPipe[0]);
    close(outPipe[1]);

    fcntl(outPipe[0], F_SETFL, O_NONBLOCK);
}

void CgiHandler::checkTimeout(pid_t pid, int outFd, time_t start) {
    if (time(NULL) - start > 5)
    {
        kill(pid, SIGKILL);

        waitpid(pid, NULL, 0);

        close(outFd);

        throw HttpException(504, "CGI timeout");
    }
}

void CgiHandler::readCgiOutput(int outFd, pid_t pid, std::string& output, int& status) {
    char buffer[4096];

    status = 0;
    ssize_t bytes;

    time_t start = time(NULL);

    while (true)
    {
        bytes = read(outFd, buffer, sizeof(buffer));

        if (bytes > 0)
            output.append(buffer, bytes);
        else if (bytes == -1 && errno != EAGAIN)
            break;

        pid_t result = waitpid(pid, &status, WNOHANG);

        if (result == pid)
            break;

        checkTimeout(pid, outFd, start);
    }

    while ((bytes = read(outFd, buffer, sizeof(buffer))) > 0)
        output.append(buffer, bytes);
}

void CgiHandler::executeChild(int inPipe[2], int outPipe[2]) {
    setupChildPipes(inPipe, outPipe);

    std::vector<std::string> envStorage;
    std::vector<char*> envp;

    envp = envToEnvpVector(envStorage);

    executeScript(scriptPath, envp);
}

std::string CgiHandler::execute()
{
    buildEnv();

    if (pipe(inPipe) == -1)
        throw HttpException(500, "pipe failed");

    if (pipe(outPipe) == -1)
    {
        close(inPipe[0]);
        close(inPipe[1]);
        throw HttpException(500, "pipe failed");
    }
    pid = fork();
    if (pid < 0)
    {
        closePipes(inPipe, outPipe);
        throw HttpException(500, "fork failed");
    }
    if (pid == 0)
        executeChild(inPipe, outPipe);
    setupParentPipes(inPipe, outPipe);

    if (request.method == "POST" && !request.body.empty())
        handlePostBody(inPipe);

    close(inPipe[1]);

    readCgiOutput(outPipe[0], pid, output, status);

    close(outPipe[0]);

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        throw HttpException(502, "Bad Gateway");

    return output;
}
