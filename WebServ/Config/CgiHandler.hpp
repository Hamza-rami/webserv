#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include <string>
#include <map>
#include "../Request/HttpRequest.hpp"
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>

class CgiHandler {
    public:
        CgiHandler(const HttpRequest& request, const std::string& scriptPath);
        std::string execute();

    private:
        const HttpRequest& request;
        std::string scriptPath;
        std::map<std::string, std::string> env;
        int inPipe[2];
        int outPipe[2];
        pid_t pid;
        std::string output;
        int status;

        void buildEnv();
        std::vector<char*> envToEnvpVector(std::vector<std::string>& storage) const;
        void handlePostBody(int inPipe[2]);
        void setupParentPipes(int inPipe[2], int outPipe[2]);
        void checkTimeout(pid_t pid, int outFd, time_t start);
        void readCgiOutput(int outFd, pid_t pid, std::string& output, int& status);
        void executeChild(int inPipe[2], int outPipe[2]);
};
 

#endif