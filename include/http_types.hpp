/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_types.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/01 21:23:46 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/04/30 18:28:59 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_TYPES_HPP
#define HTTP_TYPES_HPP

#include <string>
#include <map>

class Request
{
public:
    int connection_port;

    std::string method;
    std::string uri;        // full path + optional query
    std::string url_path;   // path only (/upload/file)
    std::string query;      // after '?'

    std::string version;    // HTTP/1.1
    std::map<std::string, std::string> headers;

    std::string body;
    std::size_t body_size;
    // std::string persistent_connection;
    int keep_alive;

    Request();
};

#endif
