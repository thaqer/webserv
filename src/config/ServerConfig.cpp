/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dqaddomi <dqaddomi@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/16 20:13:33 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/04/14 20:25:20 by dqaddomi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "config.hpp"

ServerConfig::ServerConfig(): port("0"), fd(0), client_max_body_size(0) {}

ServerConfig::ServerConfig(const ServerConfig& other)
    : host(other.host), port(other.port), root(other.root), index(other.index),
      fd(other.fd), client_max_body_size(other.client_max_body_size),
      error_pages(other.error_pages), cgi_extension(other.cgi_extension),
      locations(other.locations) {}

ServerConfig& ServerConfig::operator=(const ServerConfig& other)
{
    if (this != &other)
    {
        host = other.host;
        port = other.port;
        root = other.root;
        index = other.index;
        client_max_body_size = other.client_max_body_size;
        error_pages = other.error_pages;
        cgi_extension = other.cgi_extension;
        locations = other.locations;
        fd = other.fd;
    }
    return *this;
}

ServerConfig::~ServerConfig() {}
