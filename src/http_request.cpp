#include "http_request.hpp"
#include <map>
#include <iostream>

// ── Request default constructor (was in server.cpp, belongs here) ────────────
Request::Request(): connection_port(0), body_size(0), keep_alive(0) {}

// ── HttpRequest ──────────────────────────────────────────────────────────────

HttpRequest::HttpRequest()
    : _parser(0)   // max_body_size = 0 → unlimited at parse level
{}

void HttpRequest::feed(const char* data, std::size_t len)
{
    _parser.feed(data, len);
}

bool HttpRequest::isComplete() const
{
    return _parser.is_complete();
}

bool HttpRequest::parse(const std::string& raw)
{
    _parser.reset();
    _parser.feed(raw.c_str(), raw.size());
    return _parser.is_complete();
}

std::string HttpRequest::getMethod() const
{
    return _parser.get_request().method;
}

std::string HttpRequest::getUri() const
{
    return _parser.get_request().url_path;
}

int HttpRequest::get_keepAlive() const
{
	return (_parser.get_request().keep_alive);
}

std::string HttpRequest::getQueryString() const
{
    return _parser.get_request().query;
}

std::string HttpRequest::getVersion() const
{
    return _parser.get_request().version;
} 

std::string HttpRequest::getHeader(const std::string& key) const
{
    const std::map<std::string, std::string>& h = _parser.get_request().headers;
    std::map<std::string, std::string>::const_iterator it = h.find(key);
    if (it != h.end())
        return it->second;
    return "";
}

std::string HttpRequest::getBody() const
{
    return _parser.get_request().body;
}

bool HttpRequest::hasError() const
{
    return _parser.has_error();
}

int HttpRequest::getErrorCode() const
{
    return _parser.get_error_code();
}

Request& HttpRequest::getRaw()
{
    // _parser.get_request() returns const Request& — safe to cast since
    // the underlying object is non-const (it lives inside HttpParser).
    return const_cast<Request&>(_parser.get_request());
}

const Request& HttpRequest::getRaw() const
{
    return _parser.get_request();
}
