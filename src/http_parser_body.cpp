/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser_body.cpp                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: daniah <daniah@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/26 11:00:48 by daniah            #+#    #+#             */
/*   Updated: 2026/04/10 23:11:08 by daniah           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_parser.hpp"

bool HttpParser::parse_body_cl()
{
	if (buffer.size() < content_length)
		return (false);
	request.body = buffer.substr(0, content_length);
	request.body_size = content_length;
	buffer.erase(0, content_length);
	state = PARSE_COMPLETE;
	return (true);
}

bool HttpParser::parse_body_chunked()
{
	while (true)
	{
		if (!chunk_reading_data)
		{
			std::string size_line;
			if (!extract_line(size_line))
				return (false);
			std::size_t semi = size_line.find(';');
			if (semi != std::string::npos)
				size_line = size_line.substr(0, semi);
			size_line = trim_value(size_line);
			if (size_line.empty())
			{
				set_error(400);
				return (false);
			}
			std::size_t chunk_size = parse_hex(size_line);
			if (chunk_size == static_cast<std::size_t>(-1))
			{
				set_error(400);
				return (false);
			}
			if (chunk_size > 0 && max_body_size > 0 && request.body.size() + chunk_size > max_body_size)
			{
				set_error(413);
				return (false);
			}
			chunk_bytes_remaining = chunk_size;
			chunk_reading_data    = true;
		}
		else
		{
			if (buffer.size() < chunk_bytes_remaining + 2)
				return (false);
			if (chunk_bytes_remaining > 0)
				request.body.append(buffer, 0, chunk_bytes_remaining);
			buffer.erase(0, chunk_bytes_remaining + 2);
			bool was_last_chunk = (chunk_bytes_remaining == 0);
			chunk_bytes_remaining = 0;
			chunk_reading_data    = false;
			if (was_last_chunk)
			{
				request.body_size = request.body.size();
				state = PARSE_COMPLETE;
				return (true);
			}
		}
	}
}
