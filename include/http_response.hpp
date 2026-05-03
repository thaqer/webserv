#ifndef HTTP_RESPONSE_HPP
#define HTTP_RESPONSE_HPP

#include <string>
#include <map>
#include <cstddef>
#include "http_response.hpp"
#include "handler.hpp"
#include "config.hpp"

class ActionResult;
class HttpResponse
{
public:
	HttpResponse();

	void        setStatus(int code);
	void        setHeader(const std::string& key, const std::string& value);
	void        setBody(const std::string& body);
	void        build();

	std::string nextChunk(std::size_t n);
	bool        isDone()                   const;
	void        rewindBytes(std::size_t n);
	void buildFromResult(const ActionResult& result,const ServerConfig& cfg);

private:
	int         _statusCode;
	std::string _reason;
	std::map<std::string, std::string> _headers;
	std::string _body;
	std::string _raw;
	std::size_t _bytesSent;

	static std::string status_message(int code);
	static std::string status_line(int code);
	static std::string size_to_str(std::size_t n);
	static std::string get_date_header();
	static std::string guess_content_type(const std::string& file_path);
	static std::string load_file(const std::string& path);
	static std::string default_error_body(int code);
};

#endif
