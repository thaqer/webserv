#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP

#include <string>
#include "http_parser.hpp"
#include "http_types.hpp"

class HttpRequest
{
public:
    HttpRequest();

    // incremental feed — call this instead of parse() for socket data
    void feed(const char* data, std::size_t len);
    bool isComplete() const;

    // full-buffer parse (resets first) — kept for legacy callers
    bool parse(const std::string& raw);

    std::string getMethod()                    const;
    std::string getUri()                       const;
    std::string getQueryString()               const;
    std::string getHeader(const std::string& key) const;
    std::string getBody()                      const;
    bool        hasError()                     const;
    int         getErrorCode()                 const;
    int        get_keepAlive()                const;
    std::string getVersion()                   const;        


    // mutable accessor — lets processRequest stamp connection_port before routing
    Request&       getRaw();
    const Request& getRaw() const;

private:
    HttpParser _parser;
};

#endif
