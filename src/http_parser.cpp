/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/22 10:20:05 by daniah            #+#    #+#             */
/*   Updated: 2026/04/28 21:32:21 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_parser.hpp"
#include <cctype>
#include <sstream>
#include <map>

extern const std::size_t MAX_LINE_LEN = 8192;

HttpParser::HttpParser(std::size_t max_body_size): state(PARSE_REQUEST_LINE)
	, error_code(0)
	, max_body_size(max_body_size)
	, content_length(0)
	, is_chunked(false)
	, chunk_reading_data(false)
	, chunk_bytes_remaining(0)
{}

void HttpParser::feed(const char* data, std::size_t len)
{
	if (state == PARSE_COMPLETE || state == PARSE_ERROR)
		return ;
	buffer.append(data, len);
	advance();
}

void HttpParser::reset()
{
	buffer.clear();
	state = PARSE_REQUEST_LINE;
	error_code = 0;
	request = Request();
	content_length= 0;
	is_chunked = false;
	chunk_reading_data = false;
	chunk_bytes_remaining = 0;
}

HttpParser::ParseState HttpParser::get_state() const
{
	return(state);
}

bool HttpParser::is_complete() const
{
	return(state == PARSE_COMPLETE);
}

bool HttpParser::has_error() const
{
	return(state == PARSE_ERROR);
}

int HttpParser::get_error_code() const
{
	return (error_code);
}

const Request& HttpParser::get_request() const
{
	return (request);
}

void HttpParser::set_error(int code)
{
	error_code = code;
	state = PARSE_ERROR;
}

void HttpParser::advance()
{
	bool progressed = true;
	while (progressed && state != PARSE_COMPLETE && state != PARSE_ERROR)
	{
		progressed = false;
		if (state == PARSE_REQUEST_LINE)
			progressed = parse_request_line();
		else if (state == PARSE_HEADERS)
			progressed = parse_headers();
		else if (state == PARSE_BODY_CL)
			progressed = parse_body_cl();
		else if (state == PARSE_BODY_CHUNKED)
			progressed = parse_body_chunked();
	}
}
