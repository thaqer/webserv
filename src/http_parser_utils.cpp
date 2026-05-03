/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser_utils.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: daniah <daniah@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/23 09:10:17 by daniah            #+#    #+#             */
/*   Updated: 2026/04/08 22:47:52 by daniah           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_parser.hpp"
#include <cctype>

extern const std::size_t MAX_LINE_LEN;

bool HttpParser::extract_line(std::string& out)
{
	std::size_t pos = buffer.find("\r\n");
	if (pos == std::string::npos)
	{
		if (buffer.size() > MAX_LINE_LEN)
			set_error(400);
		return (false);
	}
	if (pos > MAX_LINE_LEN)
	{
		set_error(400);
		return (false);
	}
	out = buffer.substr(0, pos);
	buffer.erase(0, pos + 2);
	return (true);
}

std::string HttpParser::normalize_header_key(const std::string& key) const
{
	std::string result;
	result.reserve(key.size());
	std::size_t i = 0;
	while (i < key.size())
	{
		result += static_cast<char>(std::tolower(static_cast<unsigned char>(key[i])));
		++i;
	}
	return (result);
}

std::string HttpParser::trim_value(const std::string& s) const
{
	std::size_t start = 0;
	while (start < s.size() && (s[start] == ' ' || s[start] == '\t'))
		++start;
	std::size_t end = s.size();
	while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t'))
		--end;
	return (s.substr(start, end - start));
}

std::size_t HttpParser::parse_hex(const std::string& s) const
{
	if (s.empty())
		return (static_cast<std::size_t>(-1));
	std::size_t result = 0;
	std::size_t i = 0;
	while (i < s.size())
	{
		unsigned char c = static_cast<unsigned char>(s[i]);
		result <<= 4;
		if (c >= '0' && c <= '9')
			result |= static_cast<std::size_t>(c - '0');
		else if (c >= 'a' && c <= 'f')
			result |= static_cast<std::size_t>(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			result |= static_cast<std::size_t>(c - 'A' + 10);
		else
			return (static_cast<std::size_t>(-1));
		++i;
	}
	return (result);
}
