#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include "LocationConfig.hpp"

class ServerConfig {
    public:
        int listen;
        std::string host;
        std::string root;
        std::string server_names;
        std::vector<std::string> index_files;
        std::map<int, std::string> error_pages;

        size_t client_max_body_size;
        bool has_client_max_body_size;

        std::vector<LocationConfig> locations;
    
        ServerConfig() 
            : listen(-1),
              client_max_body_size(0),
              has_client_max_body_size(false) {}
};

#endif