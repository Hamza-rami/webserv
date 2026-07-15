#ifndef LOCATIONCONFIG_HPP
#define LOCATIONCONFIG_HPP

#include <string>
#include <vector>

class ServerConfig;

class LocationConfig {
    public:
        std::string path;
        std::string root;
        std::vector<std::string> methods;
        std::vector<std::string> index_files;

        bool autoindex;

        size_t client_max_body_size;
        bool has_client_max_body_size;

        bool has_return;
        int return_code;
        std::string return_url;

        LocationConfig()
            : autoindex(false),
              client_max_body_size(0),
              has_client_max_body_size(false),
              has_return(false),
              return_code(-1) {}
};

#endif