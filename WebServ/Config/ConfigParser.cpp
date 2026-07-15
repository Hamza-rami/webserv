#include "ConfigParser.hpp"
#include <fstream>
#include <stdexcept>
# include <limits>

bool isValidMethod(const std::string &t) {
    return (t == "GET" || t == "POST" || t == "DELETE");
}

bool isNumber(const std::string& s) {
    for (size_t i = 0; i < s.size(); i++) {
        if (!isdigit(s[i]))
            return false;
    }
    return true;
}

std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream iss(s);
    while(iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t");
    size_t last = s.find_last_not_of(" \t");
    if (start == std::string::npos)
        return "";
    return s.substr(start, last - start + 1);
}

std::vector<ServerConfig> ConfigParser::parse(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open())
        throw std::runtime_error("Cannot open config file");

    std::vector<ServerConfig> servers;
    ServerConfig currentServer;
    LocationConfig currentLocation;

    std::string line;
    ParseState state = OUTSIDE;

    while (std::getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#')
            continue;
        size_t comment = line.find('#');
        if (comment != std::string::npos)
            line = line.substr(0, comment);
            
        line = trim(line);

        if (line == "server {") {
            if (state != OUTSIDE)
                throw std::runtime_error("server block inside another block");

            currentServer = ServerConfig();
            state = INSIDE_SERVER;
            continue;
        }

        if (state == INSIDE_SERVER && line.find("location") == 0) {
            size_t bracePos = line.find("{");
            if (bracePos == std::string::npos)
                throw std::runtime_error("location without {");

            std::string path = trim(line.substr(8, bracePos - 8));
            if (path.empty())
                throw std::runtime_error("location without path");

            if (path[0] != '/')
                throw std::runtime_error("Location path must start with /");

            currentLocation = LocationConfig();
            currentLocation.path = path;
            state = INSIDE_LOCATION;
            continue;
        }

        if (line == "}") {
            if (state == INSIDE_LOCATION) {
                currentServer.locations.push_back(currentLocation);
                state = INSIDE_SERVER;
            }
            else if (state == INSIDE_SERVER) {
                if (currentServer.listen == -1)
                    throw std::runtime_error("server missing listen");
                if (currentServer.root.empty())
                    throw std::runtime_error("server missing root");

                servers.push_back(currentServer);
                state = OUTSIDE;
            }
            else {
                throw std::runtime_error("Unexpected }");
            }
            continue;
        }

        if (state == INSIDE_SERVER) {
            if (line[line.size() - 1] != ';')
                throw std::runtime_error("Missing ;");
            if (line[0] == ';')
                throw std::runtime_error("semicolon without value");
            line.erase(line.size() - 1);
            line = trim(line);
            if (line[line.size() - 1] == ';')
                throw std::runtime_error("extra semicolon ;");

            std::vector<std::string> tokens = split(line);
            if (tokens.empty())
                continue;

            if (tokens[0] == "listen") {
                if (tokens.size() != 2)
                    throw std::runtime_error("Invalid listen directives");

                if (!isNumber(tokens[1]))
                    throw std::runtime_error("listen must be a number");

                int port = std::atoi(tokens[1].c_str());

                if (port < 1024 || port > 65535)
                    throw std::runtime_error("Invalid port range");

                currentServer.listen = port;
            }
            else if (tokens[0] == "host") {
                if (tokens.size() != 2)
                    throw std::runtime_error("Invalid host directives");

                currentServer.host = tokens[1];
            }
            else if (tokens[0] == "root") {
                if (tokens.size() != 2)
                    throw std::runtime_error("Invalid root directives");

                currentServer.root = tokens[1];
            }
            else if (tokens[0] == "index") {
                if (tokens.size() < 2)
                    throw std::runtime_error("index empty");

                currentServer.index_files.clear();
                for (size_t i = 1; i < tokens.size(); i++)
                    currentServer.index_files.push_back(tokens[i]);
            }
            else if (tokens[0] == "error_page") {
                if (tokens.size() != 3)
                    throw std::runtime_error("Invalid error_page directive");

                if (!isNumber(tokens[1]))
                    throw std::runtime_error("Invalid error code");

                int code = std::atoi(tokens[1].c_str());

                if (code < 100 || code > 599)
                    throw std::runtime_error("Invalid HTTP error code");

                currentServer.error_pages[code] = tokens[2];
            }
            else if (tokens[0] == "client_max_body_size") {
                if (tokens.size() != 2)
                    throw std::runtime_error("Invalid client_max_body_size");

                std::string value = tokens[1];
                size_t multiplier = 1;
                char last = value[value.size() - 1];

                if (last == 'K' || last == 'k') {
                    multiplier = 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }
                else if (last == 'M' || last == 'm') {
                    multiplier = 1024ULL * 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }
                else if (last == 'G' || last == 'g') {
                    multiplier = 1024ULL * 1024ULL * 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }

                if (!isNumber(value))
                    throw std::runtime_error("Invalid body size number");

                unsigned long long base = std::strtoull(value.c_str(), NULL, 10);

                if (base == 0)
                    throw std::runtime_error("Invalid body size");

                if (base > std::numeric_limits<unsigned long long>::max() / multiplier)
                    throw std::runtime_error("Body size overflow");
                currentServer.client_max_body_size = base * multiplier;
                currentServer.has_client_max_body_size = true;
            }
            else
                throw std::runtime_error("Unknown directive in server");

            continue;
        }

        if (state == INSIDE_LOCATION) {
            if (line[line.size() - 1] != ';')
                throw std::runtime_error("Missing ;");
            if (line[0] == ';')
                throw std::runtime_error("semicolon without value");

            line.erase(line.size() - 1);
            line = trim(line);

            if (line[line.size() - 1] == ';')
                throw std::runtime_error("extra semicolon ;");

            std::vector<std::string> t = split(line);

            if (line.empty())
                continue;

            if (t[0] == "methods") {
                if (t.size() < 2)
                    throw std::runtime_error("methods empty");

                currentLocation.methods.clear();
                for (size_t i = 1; i < t.size(); i++) {
                    if (!isValidMethod(t[i]))
                        throw std::runtime_error("Invalid http method");
                    currentLocation.methods.push_back(t[i]);
                }
            }
            else if (t[0] == "index") {
                if (t.size() < 2)
                    throw std::runtime_error("index empty");

                currentLocation.index_files.clear();
                for (size_t i = 1; i < t.size(); i++)
                    currentLocation.index_files.push_back(t[i]);
            }
            else if (t[0] == "root") {
                if (t.size() != 2)
                    throw std::runtime_error("Invalid root in location");

                currentLocation.root = t[1];
            }
            else if (t[0] == "autoindex") {
                if (t.size() != 2)
                    throw std::runtime_error("Invalid autoindex");

                if (t[1] == "on")
                    currentLocation.autoindex = true;
                else if (t[1] == "off")
                    currentLocation.autoindex = false;
                else
                    throw std::runtime_error("autoindex must be on/off");
            }
            else if (t[0] == "client_max_body_size") {
                if (t.size() != 2)
                    throw std::runtime_error("Invalid client_max_body_size");

                std::string value = t[1];
                size_t multiplier = 1;
                char last = value[value.size() - 1];

                if (last == 'K' || last == 'k') {
                    multiplier = 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }
                else if (last == 'M' || last == 'm') {
                    multiplier = 1024ULL * 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }
                else if (last == 'G' || last == 'g') {
                    multiplier = 1024ULL * 1024ULL * 1024ULL;
                    value = value.substr(0, value.size() - 1);
                }

                if (!isNumber(value))
                    throw std::runtime_error("Invalid body size number");

                unsigned long long base = std::strtoull(value.c_str(), NULL, 10);

                if (base == 0)
                    throw std::runtime_error("Invalid body size");

                if (base > std::numeric_limits<unsigned long long>::max() / multiplier)
                    throw std::runtime_error("Body size overflow");
                currentLocation.client_max_body_size = base * multiplier;
                currentLocation.has_client_max_body_size = true;
            }
            else if (t[0] == "return") {
                if (t.size() != 3)
                    throw std::runtime_error("Invalid return directive");

                const std::string& codeStr = t[1];

                for (size_t i = 0; i < codeStr.size(); i++) {
                    if (!isdigit(codeStr[i]))
                        throw std::runtime_error("Return code must be a number");
                }

                int code = std::atoi(codeStr.c_str());

                if (code < 100 || code > 599)
                    throw std::runtime_error("Invalid HTTP return code");

                if (t[2].empty())
                    throw std::runtime_error("Return URL is empty");

                currentLocation.has_return = true;
                currentLocation.return_code = code;
                currentLocation.return_url = t[2];
            }
            else
                throw std::runtime_error("Unknown directive in location");

            continue;
        }

        throw std::runtime_error("Invalid line : " + line);
    }

    if (servers.empty())
        throw std::runtime_error("No server block found");

    if (state != OUTSIDE)
        throw std::runtime_error("Unclosed block");

    return servers;
}