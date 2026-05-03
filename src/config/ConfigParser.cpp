#include "config.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

std::vector<ServerConfig> ConfigParser::_servers;

ConfigParser::ConfigParser(std::string config_path)
{
    parseFile(config_path, _servers);
}
int ConfigParser::parseFile(const std::string& config_path, std::vector<ServerConfig>& servers)
{
    servers.clear();

    std::ifstream file(config_path.c_str());
    if (!file.is_open())
    {
        std::cerr << "Error: Could not open config file: " << config_path << std::endl;
        return -1;
    }

    std::string line;
    bool in_server = false;
    bool in_location = false;

    ServerConfig current_server;
    LocationConfig current_location;

    while (std::getline(file, line))
    {
        std::string::size_type hash_pos = line.find('#');
        if (hash_pos != std::string::npos)
            line = line.substr(0, hash_pos);

        line = trim(line);
        if (line.empty())
            continue;

        line = normalize(line);
        std::vector<std::string> tokens = splitTokens(line);
        tokens.erase(std::remove(tokens.begin(), tokens.end(), ";"), tokens.end());
        if (tokens.empty())
            continue;

        if (tokens[0] == "}")
        {
            if (in_location)
            {
                current_server.locations.push_back(current_location);
                in_location = false;
            }
            else if (in_server)
            {
                servers.push_back(current_server);
                in_server = false;
            }
            continue;
        }

        if (tokens[0] == "{")
            continue;

        if (!in_server)
        {
            if (tokens[0] == "server")
            {
                current_server = ServerConfig();
                in_server = true;
            }
            continue;
        }

        if (in_server && !in_location)
        {
            if (tokens[0] == "location" && tokens.size() >= 2)
            {
                current_location = LocationConfig();
                current_location.path_prefix = tokens[1];
                current_location.root = current_server.root;
                current_location.index_file = current_server.index;
                current_location.autoindex = false;
                current_location.upload_enabled = false;
                current_location.has_redirect = false;
                current_location.redirect_code = 0;
                current_location.max_body_size = current_server.client_max_body_size;
                current_location.cgi_extension = current_server.cgi_extension;
                in_location = true;
                continue;
            }
            if (tokens[0] == "root" && tokens.size() >= 2)
            {
                current_server.root = tokens[1];
            }
            else if (tokens[0] == "index" && tokens.size() >= 2)
            {
                current_server.index = tokens[1];
            }
            else if ((tokens[0] == "cgi_extension" || tokens[0] == "cgi") && tokens.size() >= 3)
            {
                current_server.cgi_extension[tokens[1]] = tokens[2];
            }
            else if (tokens[0] == "host" && tokens.size() >= 2)
            {
                current_server.host = tokens[1];
            }
            else if (tokens[0] == "port" && tokens.size() >= 2)
            {
                current_server.port = tokens[1];
            }
            else if (tokens[0] == "listen" && tokens.size() >= 2)
            {
                std::string listen_value = tokens[1];
                std::string::size_type colon = listen_value.find(':');
                if (colon != std::string::npos)
                {
                    current_server.host = listen_value.substr(0, colon);
                    current_server.port = listen_value.substr(colon + 1);
                }
                else
                {
                    if (listen_value.find('.') != std::string::npos)
                        current_server.host = listen_value;
                    else if (!listen_value.empty() && std::isdigit(static_cast<unsigned char>(listen_value[0])) != 0)
                        current_server.port = listen_value.c_str();
                    else
                        current_server.host = listen_value;
                }
            }
            else if (tokens[0] == "client_max_body_size" && tokens.size() >= 2)
            {
                current_server.client_max_body_size = toSizeT(tokens[1]);
            }
            else if (tokens[0] == "error_page" && tokens.size() >= 3)
            {
                int code = std::atoi(tokens[1].c_str());
                current_server.error_pages[code] = tokens[2];
            }

            continue;
        }

        if (in_server && in_location)
        {
            parseLocationDirective(tokens, current_location);
            continue;
        }
    }

    if (in_location || in_server)
    {
        std::cerr << "Error: Unclosed block in config file: " << config_path << std::endl;
        return -1;
    }

    return 0;
}

void ConfigParser::parseLocationDirective(const std::vector<std::string>& tokens, LocationConfig& current_location)
{
    if (tokens.empty())
        return;

    if (tokens[0] == "root" && tokens.size() >= 2)
    {
        current_location.root = tokens[1];
    }
    else if (tokens[0] == "index" && tokens.size() >= 2)
    {
        current_location.index_file = tokens[1];
    }
    else if (tokens[0] == "autoindex" && tokens.size() >= 2)
    {
        if (tokens[1] == "on" || tokens[1] == "true" || tokens[1] == "1")
            current_location.autoindex = true;
        else
            current_location.autoindex = false;
    }
    else if ((tokens[0] == "allowed_methods" || tokens[0] == "allow_methods") && tokens.size() >= 2)
    {
        current_location.allowed_methods.clear();
        std::size_t i = 1;
        while (i < tokens.size())
        {
            if (tokens[i] == "GET" || tokens[i] == "POST" || tokens[i] == "DELETE")
                current_location.allowed_methods.push_back(tokens[i]);
            ++i;
        }
    }
    else if (tokens[0] == "upload_enabled" || tokens[0] == "upload_enable" || tokens[0] == "upload")
    {
        if (tokens.size() >= 2 && (tokens[1] == "on" || tokens[1] == "true" || tokens[1] == "1"))
            current_location.upload_enabled = true;
        else
            current_location.upload_enabled = false;
    }
    else if ((tokens[0] == "upload_path" || tokens[0] == "upload_store") && tokens.size() >= 2)
    {
        current_location.upload_path = tokens[1];
    }
    else if (tokens[0] == "max_body_size" && tokens.size() >= 2)
    {
        current_location.max_body_size = toSizeT(tokens[1]);
    }
    else if (tokens[0] == "cgi_extension" || tokens[0] == "cgi")
    {
        if (tokens.size() >= 3)
            current_location.cgi_extension[tokens[1]] = tokens[2];
    }
    else if (tokens[0] == "redirect" && tokens.size() >= 3)
    {
        current_location.has_redirect = true;
        current_location.redirect_code = std::atoi(tokens[1].c_str());
        current_location.redirect_to = tokens[2];
    }
}

std::vector<std::string> ConfigParser::splitTokens(const std::string& line)
{
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok)
        tokens.push_back(tok);
    return tokens;
}

std::size_t ConfigParser::toSizeT(const std::string& value)
{
    std::istringstream iss(value);
    std::size_t converted = 0;
    iss >> converted;
    return converted;
}

std::string ConfigParser::trim(const std::string& str)
{
    std::size_t first = str.find_first_not_of(" \t");
    if (first == std::string::npos)
        return "";
    std::size_t last = str.find_last_not_of(" \t");
    return str.substr(first, last - first + 1);
}

std::string ConfigParser::normalize(const std::string& str)
{
    std::string result;
    std::size_t i = 0;
    while (i < str.size())
    {
        if (str[i] == '{' || str[i] == '}' || str[i] == ';')
        {
            result += ' ';
            result += str[i];
            result += ' ';
            ++i;
        }
        else
        {
            result += str[i];
            ++i;
        }
    }
    return result;
}
