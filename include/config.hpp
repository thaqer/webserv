/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dqaddomi <dqaddomi@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 19:30:21 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/04/14 20:40:27 by dqaddomi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>
#include <iostream>
#include <map>

class LocationConfig
{
public:
    std::string path_prefix;
    std::string root;
    std::vector<std::string> allowed_methods;
    bool autoindex;
    std::string index_file;

    bool upload_enabled;
    std::string upload_path;

    std::size_t max_body_size;

    std::map<std::string, std::string> cgi_extension;

    bool has_redirect;
    int redirect_code;
    std::string redirect_to;

    LocationConfig();
};

class ServerConfig
{
public:
    std::string host;
    std::string port;
    std::string root;
    std::string index;
    std::size_t fd;
    std::size_t client_max_body_size;

    std::map<int, std::string> error_pages;
    std::map<std::string, std::string> cgi_extension;

    std::vector<LocationConfig> locations;

    ServerConfig();
    ServerConfig(const ServerConfig& other) ;
    ServerConfig& operator=(const ServerConfig& other);
    ~ServerConfig();
};

// old ServerConfig had int port and no fd field — replaced by the version above that uses std::string port and adds fd (daniah)


class ConfigParser
{
    public:
        static int parseFile(const std::string& config_path, std::vector<ServerConfig>& servers);
        static std::vector<ServerConfig> _servers;
        
        ConfigParser(std::string config_path);

    private:
        static std::string trim(const std::string& str);
        static std::string normalize(const std::string& str);
        static std::vector<std::string> splitTokens(const std::string& line);
        static std::size_t toSizeT(const std::string& value);
        static void parseLocationDirective(const std::vector<std::string>& tokens, LocationConfig& current_location);

};
// old ConfigParser had no constructor — replaced by the version above that adds ConfigParser(string) (daniah)

class ConfigMatcher
{
public:
    static const ServerConfig* matchServer(const std::vector<ServerConfig>& servers, int port);
    static const LocationConfig* matchLocation(const std::vector<LocationConfig>& locations, const std::string& url_path);

private:
    static bool isLocationPrefixMatch(const std::string& prefix, const std::string& url_path);
};

class ConfigPrinter
{
public:
    static void print(const std::vector<ServerConfig>& servers);
};

#endif
