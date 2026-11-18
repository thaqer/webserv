/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser_headers.cpp                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 14:30:22 by daniah            #+#    #+#             */
/*   Updated: 2026/04/30 19:03:55 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_parser.hpp"
#include <cctype>
#include <sstream>
#include <map>
#include <iostream>

bool HttpParser::parse_headers()
{
	while (true)
	{
		std::string line;
		if (!extract_line(line))
			return (false);
		if (line.empty())
			return (finalize_headers());
		std::size_t colon = line.find(':');
		if (colon == std::string::npos)
		{
			set_error(400);
			return (false);
		}
		std::string key = normalize_header_key(line.substr(0, colon));
		std::string value= trim_value(line.substr(colon + 1));
		if (key.empty())
		{
			set_error(400);
			return (false);
		}
		request.headers[key] =value;
	}
}

bool HttpParser::finalize_headers()
{
	if (request.version == "HTTP/1.1" && request.headers.find("host") == request.headers.end())
	{
		set_error(400);
		return(false);
	}
	std::map<std::string, std::string>::const_iterator te =request.headers.find("transfer-encoding");
	if (te != request.headers.end())
	{
		std::string te_val= te->second;
		std::size_t i =0;
		while (i < te_val.size())
		{
			te_val[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(te_val[i])));
			++i;
		}
		if (te_val != "chunked")
		{
			set_error(501);
			return (false);
		}
		if (request.version == "HTTP/1.0")
		{
			set_error(400);
			return (false);
		}
		is_chunked = true;
	}
	std::map<std::string, std::string>::const_iterator cl =request.headers.find("content-length");
	if (cl != request.headers.end())
	{
		// Digits only: ">>" into an unsigned type would turn "-5" into a huge
		// number, and would accept trailing junk such as "12abc".
		std::istringstream iss(cl->second);
		if (cl->second.empty()
			|| cl->second.find_first_not_of("0123456789") != std::string::npos
			|| !(iss >> content_length))
		{
			set_error(400);
			return(false);
		}
		if (max_body_size > 0 && content_length > max_body_size)
		{
			set_error(413);
			return (false);
		}
	}
	if (is_chunked)
	{
		state= PARSE_BODY_CHUNKED;
		chunk_reading_data= false;
		chunk_bytes_remaining =0;
	}
	else if (content_length > 0)
	{
		state = PARSE_BODY_CL;
	}
	else
	{
		state = PARSE_COMPLETE;
	}
	std::map<std::string, std::string>::const_iterator conn = request.headers.find("connection");
	if (conn != request.headers.end())
	{
		if (normalize_header_key(conn->second) == "keep-alive")
			request.keep_alive = 1;
		else if (normalize_header_key(conn->second) == "close")
			request.keep_alive = 2;
	}
	else
		request.keep_alive = 0;
	return(true);
}
