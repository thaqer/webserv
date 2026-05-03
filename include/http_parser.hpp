/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   http_parser.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/19 10:14:32 by daniah            #+#    #+#             */
/*   Updated: 2026/04/30 18:41:01 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTP_PARSER_HPP
#define HTTP_PARSER_HPP

#include <string>
#include <cstddef>
#include "http_types.hpp"

class HttpParser
{
public:
	enum ParseState
	{
		PARSE_REQUEST_LINE,   // waiting for "GET /path HTTP/1.1\r\n"
		PARSE_HEADERS,        // waiting for headers + blank line
		PARSE_BODY_CL,        // reading exact Content-Length bytes
		PARSE_BODY_CHUNKED,   // decoding chunked transfer encoding
		PARSE_COMPLETE,       // full request is ready
		PARSE_ERROR           // bad request — check get_error_code()
	};

	explicit HttpParser(std::size_t max_body_size);

	void feed(const char* data, std::size_t len);

	ParseState     get_state()      const;
	bool           is_complete()    const;
	bool           has_error()      const;
	int            get_error_code() const; //hTTP status: 400, 405, 413, 501, 505
	const Request& get_request()    const; //valid only when is_complete() == true
	void reset();

private:
	std::string buffer;                 //raw bytes accumulated across reads
	ParseState  state;
	int         error_code;
	Request     request;
	std::size_t max_body_size;
	std::size_t content_length;         //from Content-Length header
	bool        is_chunked;
	bool        chunk_reading_data;     //true = reading data bytes, false = reading size line
	std::size_t chunk_bytes_remaining;  //bytes still needed for current chunk

	void advance();

	bool parse_request_line();
	bool parse_headers();
	bool parse_body_cl();
	bool parse_body_chunked();

	bool extract_line(std::string& out);

	bool split_request_line(const std::string& line,
	                        std::string& method,
	                        std::string& uri,
	                        std::string& version);

	void split_uri(const std::string& uri);

	bool validate_method(const std::string& method);
	bool validate_version(const std::string& version);

	bool finalize_headers();

	// Helpers
	std::string normalize_header_key(const std::string& key) const;
	std::string trim_value(const std::string& s) const;
	std::size_t parse_hex(const std::string& s) const;
	void        set_error(int code);
};

#endif
