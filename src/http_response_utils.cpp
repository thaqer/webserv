/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_response_utils.cpp                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: daniah <daniah@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/25 09:45:11 by daniah            #+#    #+#             */
/*   Updated: 2026/04/10 23:17:56 by daniah           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_response.hpp"
#include <sstream>
#include <ctime>
#include <cctype>
#include <unistd.h>
#include <fcntl.h>

std::string HttpResponse::status_message(int code)
{
	switch (code)
	{
		case 200: 
			return ("OK");
		case 201: 
			return ("Created");
		case 204: 
			return ("No Content");
		case 301: 
			return ("Moved Permanently");
		case 400: 
			return ("Bad Request");
		case 403: 
			return ("Forbidden");
		case 404: 
			return ("Not Found");
		case 405: 
			return ("Method Not Allowed");
		case 413: 
			return ("Content Too Large");
		case 500: 
			return ("Internal Server Error");
		case 501: 
			return ("Not Implemented");
		case 502: 
			return ("Bad Gateway");
		case 504: 
			return ("Gateway Timeout");
		case 505: 
			return ("HTTP Version Not Supported");
		default:  return ("Unknown");
	}
}

std::string HttpResponse::status_line(int code)
{
	std::string line = "HTTP/1.1 ";
	line += size_to_str(static_cast<std::size_t>(code));
	line += " ";
	line += status_message(code);
	line += "\r\n";
	return (line);
}

std::string HttpResponse::size_to_str(std::size_t n)
{
	std::ostringstream oss;
	oss << n;
	return (oss.str());
}

std::string HttpResponse::get_date_header()
{
	time_t now = time(NULL);
	struct tm* gmt = gmtime(&now);
	char buf[64];
	strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", gmt);
	return (std::string(buf));
}

std::string HttpResponse::guess_content_type(const std::string& file_path)
{
	std::size_t dot = file_path.rfind('.');
	if (dot == std::string::npos)
		return ("application/octet-stream");
	std::string ext = file_path.substr(dot + 1);
	std::size_t i = 0;
	while (i < ext.size())
	{
		ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
		++i;
	}
	if (ext == "html" || ext == "htm")
	 return ("text/html");
	if (ext == "css")             
	     return ("text/css");
	if (ext == "js")     
	              return ("application/javascript");
	if (ext == "json")   
	              return ("application/json");
	if (ext == "png")   
	               return ("image/png");
	if (ext == "jpg" || ext == "jpeg")
	 return ("image/jpeg");
	if (ext == "gif")       
	           return ("image/gif");
	if (ext == "ico")         
	         return ("image/x-icon");
	if (ext == "svg")   
	               return ("image/svg+xml");
	if (ext == "txt")   
	               return ("text/plain");
	if (ext == "pdf")   
	               return ("application/pdf");
	if (ext == "zip")   
	               return ("application/zip");
	return ("application/octet-stream");
}


std::string HttpResponse::load_file(const std::string& path)
{
	int fd = open(path.c_str(), O_RDONLY);
	if (fd < 0)
		return ("");
	std::string content;
	char buf[8192];
	while (true)
	{
		ssize_t n = read(fd, buf, sizeof(buf));
		if (n > 0)
			content.append(buf, static_cast<std::size_t>(n));
		else if (n == 0)
			break;
		else
		{
			close(fd);
			return ("");
		}
	}
	close(fd);
	return (content);
}

std::string HttpResponse::default_error_body(int code)
{
	std::string code_str = size_to_str(static_cast<std::size_t>(code));
	std::string msg = status_message(code);
	std::string body;
	body  = "<!DOCTYPE html>\n<html>\n<head><title>";
	body += code_str;
	body += " ";
	body += msg;
	body += "</title></head>\n<body>\n<h1>";
	body += code_str;
	body += " ";
	body += msg;
	body += "</h1>\n</body>\n</html>\n";
	return (body);
}
