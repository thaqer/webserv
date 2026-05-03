/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   directory.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tbaniatt <tbaniatt@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/04 22:48:33 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/03/23 21:15:02 by tbaniatt         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "handler.hpp"

DirectoryHandler::DirectoryHandler(const Request& request, const LocationConfig& location,
                                   const ServerConfig& server, const std::string& resolved_path)
	: AHandler(request, location, server, resolved_path) {}

std::string DirectoryHandler::joinPaths(const std::string& left, const std::string& right) const
{
	if (left.empty())
		return right;
	if (right.empty())
		return left;
	if (left[left.size() - 1] == '/' && right[0] == '/')
		return left + right.substr(1);
	if (left[left.size() - 1] != '/' && right[0] != '/')
		return left + "/" + right;
	return left + right;
}

bool DirectoryHandler::statIsDirectory(const std::string& path) const
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0)
		return false;
	return S_ISDIR(st.st_mode);
}

std::string DirectoryHandler::escapeHtml(const std::string& value) const
{
	std::string escaped;
	escaped.reserve(value.size());

	std::size_t i = 0;
	while (i < value.size())
	{
		unsigned char c = static_cast<unsigned char>(value[i]);
		if (c == '&')
			escaped += "&amp;";
		else if (c == '<')
			escaped += "&lt;";
		else if (c == '>')
			escaped += "&gt;";
		else if (c == '"')
			escaped += "&quot;";
		else if (c == '\'')
			escaped += "&#39;";
		else
			escaped.push_back(static_cast<char>(c));
		++i;
	}
	return escaped;
}

bool DirectoryHandler::isUnreservedUriChar(unsigned char c) const
{
	return (std::isalnum(c) != 0 || c == '-' || c == '_' || c == '.' || c == '~' || c == '/');
}

std::string DirectoryHandler::encodeUriComponent(const std::string& value) const
{
	static const char* hex = "0123456789ABCDEF";
	std::string encoded;
	encoded.reserve(value.size());

	std::size_t i = 0;
	while (i < value.size())
	{
		unsigned char c = static_cast<unsigned char>(value[i]);
		if (isUnreservedUriChar(c))
			encoded.push_back(static_cast<char>(c));
		else
		{
			encoded.push_back('%');
			encoded.push_back(hex[c >> 4]);
			encoded.push_back(hex[c & 0x0F]);
		}
		++i;
	}
	return encoded;
}

ActionResult DirectoryHandler::generateAutoindex() const
{
	DIR* dir = opendir(resolved_path.c_str());
	if (dir == NULL)
		return sendError(INTERNAL_SERVER_ERROR);

	std::vector<std::string> entries;
	struct dirent* current;
	while ((current = readdir(dir)) != NULL)
	{
		std::string name = current->d_name;
		if (name == ".")
			continue;
		entries.push_back(name);
	}

	if (closedir(dir) != 0)
		return sendError(INTERNAL_SERVER_ERROR);

	std::sort(entries.begin(), entries.end());

	std::string escaped_path = escapeHtml(resolved_path);
	std::string body;
	body.reserve(128 + escaped_path.size() * 2 + entries.size() * 64);
	body += "<!DOCTYPE html>\n";
	body += "<html><head><meta charset=\"UTF-8\">";
	body += "<title>Index of ";
	body += escaped_path;
	body += "</title></head><body>\n";
	body += "<h1>Index of ";
	body += escaped_path;
	body += "</h1>\n<ul>\n";

	std::size_t i = 0;
	while (i < entries.size())
	{
		const std::string& name = entries[i];
		std::string display_name = name;
		std::string full_path = joinPaths(resolved_path, name);

		if (statIsDirectory(full_path) && (display_name.empty() || display_name[display_name.size() - 1] != '/'))
			display_name += "/";

		body += "  <li><a href=\"";
		body += encodeUriComponent(display_name);
		body += "\">";
		body += escapeHtml(display_name);
		body += "</a></li>\n";
		++i;
	}

	body += "</ul>\n</body></html>\n";

	ActionResult result;
	result.status = OK;
	result.use_file = false;
	result.body = body;
	result.headers["Content-Type"] = "text/html; charset=UTF-8";
	return result;
}

ActionResult DirectoryHandler::handle()
{
	if (!location.index_file.empty())
	{
		std::string index_path = joinPaths(resolved_path, location.index_file);
		struct stat st;

		if (stat(index_path.c_str(), &st) == 0)
		{
			if (S_ISREG(st.st_mode))
			{
				StaticFileHandler static_handler(request, location, server, index_path);
				return static_handler.handle();
			}
			return sendError(FORBIDDEN);
		}
		if (errno == EACCES || !location.autoindex)
			return sendError(FORBIDDEN);
	}

	if (location.autoindex)
		return generateAutoindex();

	return sendError(FORBIDDEN);
}
