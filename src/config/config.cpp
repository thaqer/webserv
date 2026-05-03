/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   config.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malak <malak@student.42.fr>                +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/16 20:13:33 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/03/17 17:31:33 by malak            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "config.hpp"
#include <cstdlib>

const ServerConfig* ConfigMatcher::matchServer(const std::vector<ServerConfig>& servers, int port)
{
    if (servers.empty())
        return NULL;

    std::size_t i = 0;
    while (i < servers.size())
    {
        if (std::atoi(servers[i].port.c_str()) == port)
            return &servers[i];
        ++i;
    }
    return NULL;
}

bool ConfigMatcher::isLocationPrefixMatch(const std::string& prefix, const std::string& url_path)
{
    if (prefix.empty())
        return false;
    if (prefix == "/")
        return !url_path.empty() && url_path[0] == '/';
    if (url_path.size() < prefix.size())
        return false;
    if (url_path.compare(0, prefix.size(), prefix) != 0)
        return false;
    if (url_path.size() == prefix.size())
        return true;
    char next = url_path[prefix.size()];
    return next == '/' || next == '?' || next == '#';
}

const LocationConfig* ConfigMatcher::matchLocation(const std::vector<LocationConfig>& locations, const std::string& url_path)
{
    if (locations.empty())
        return NULL;

    const LocationConfig* best_match = NULL;
    std::size_t best_len = 0;

    std::size_t i = 0;
    while (i < locations.size())
    {
        const std::string& prefix = locations[i].path_prefix;
        if (isLocationPrefixMatch(prefix, url_path) && prefix.size() > best_len)
        {
            best_match = &locations[i];
            best_len = prefix.size();
        }
        ++i;
    }
    return best_match;
}
