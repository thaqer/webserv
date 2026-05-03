/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_response.cpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/04/28 21:42:51 by dqaddomi          #+#    #+#             */
/*   Updated: 2026/04/29 11:12:22 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http_response.hpp"

HttpResponse::HttpResponse()
	: _statusCode(200)
	, _bytesSent(0)
{
	_reason = status_message(200);
}

void HttpResponse::setStatus(int code)
{
	_statusCode = code;
	_reason     = status_message(code);
}

void HttpResponse::setHeader(const std::string& key, const std::string& value)
{
	_headers[key] = value;
}

void HttpResponse::setBody(const std::string& body)
{
	_body = body;
}

void HttpResponse::build()
{
	_headers["Content-Length"] = size_to_str(_body.size());

	_raw  = "HTTP/1.1 ";
	_raw += size_to_str(static_cast<std::size_t>(_statusCode));
	_raw += " ";
	_raw += _reason;
	_raw += "\r\n";
	_raw += "Date: ";
	_raw += get_date_header();
	_raw += "\r\n";
	_raw += "Server: webserv/1.0\r\n";

	std::map<std::string, std::string>::const_iterator it = _headers.begin();
	while (it != _headers.end())
	{
		_raw += it->first;
		_raw += ": ";
		_raw += it->second;
		_raw += "\r\n";
		++it;
	}
	_raw += "\r\n";
	_raw += _body;
	_bytesSent = 0;
}

std::string HttpResponse::nextChunk(std::size_t n)
{
	if (_bytesSent >= _raw.size())
		return ("");
	std::string chunk = _raw.substr(_bytesSent, n);
	_bytesSent += chunk.size();
	return (chunk);
}

bool HttpResponse::isDone() const
{
	return (_bytesSent >= _raw.size());
}

void HttpResponse::rewindBytes(std::size_t n)
{
	if (n <= _bytesSent)
		_bytesSent -= n;
	else
		_bytesSent = 0;
}

void HttpResponse::buildFromResult(const ActionResult& result,
                                   const ServerConfig& cfg)
{
    int status = result.status;
    setStatus(status);

    for (std::map<std::string, std::string>::const_iterator it = result.headers.begin();
         it != result.headers.end(); ++it)
    {
        setHeader(it->first, it->second);
    }

    std::string body = result.body;

    if (status >= 400 && body.empty())
    {
        std::map<int, std::string>::const_iterator ep = cfg.error_pages.find(status);

        if (ep != cfg.error_pages.end())
        {
            body = load_file(ep->second);
        }

        if (body.empty())
        {
            body = default_error_body(status);
        }

        setHeader("Content-Type", "text/html; charset=UTF-8");
    }
    else if (!body.empty() &&
             result.headers.find("Content-Type") == result.headers.end())
    {
        setHeader("Content-Type", "text/html; charset=UTF-8");
    }

    setBody(body);
    build();
}