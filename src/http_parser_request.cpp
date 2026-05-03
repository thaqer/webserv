/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser_request.cpp                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: daniah <daniah@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/23 16:05:44 by daniah            #+#    #+#             */
/*   Updated: 2026/04/10 23:14:52 by daniah           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_parser.hpp"
#include <sstream>

bool HttpParser::validate_method(const std::string& method)
{
	if (method == "GET" || method == "HEAD" || method == "POST" || method == "DELETE")
		return (true);
	if (method == "PUT" || method == "PATCH" || method == "OPTIONS" || method == "CONNECT" || method == "TRACE")
	{
		set_error(405);
		return (false);
	}
	set_error(501);
	return(false);
}

bool HttpParser::validate_version(const std::string& version)
{
	if (version == "HTTP/1.1" || version == "HTTP/1.0")
		return (true);
	set_error(505);
	return (false);
}

bool HttpParser::split_request_line(const std::string& line, std::string& method, std::string& uri, std::string& version)
{
	std::istringstream iss(line);
	if (!(iss >> method >> uri >> version))
	{
		set_error(400);
		return (false);
	}
	std::string extra;
	if (iss >> extra)
	{
		set_error(400);
		return (false);
	}
	return (true);
}

void HttpParser::split_uri(const std::string& uri)
{
	request.uri = uri;
	std::size_t q = uri.find('?');
	if (q == std::string::npos)
	{
		request.url_path = uri;
		request.query    = "";
	}
	else
	{
		request.url_path = uri.substr(0, q);
		request.query    = uri.substr(q + 1);
	}
}

bool HttpParser::parse_request_line()
{
	std::string line;
	if (!extract_line(line))
		return(false);
	if (line.empty())
		return(true);
	std::string method, uri, version;
	if (!split_request_line(line, method, uri, version))
		return (false);
	if (!validate_method(method))
		return(false);
	if (!validate_version(version))
		return(false);
	if (uri.empty() || uri[0] != '/')
	{
		set_error(400);
		return (false);
	}
	request.method = method;
	request.version = version;
	split_uri(uri);
	state = PARSE_HEADERS;
	return (true);
}
