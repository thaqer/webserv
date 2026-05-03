#ifndef DECISION_HPP
#define DECISION_HPP

#include "config.hpp"
#include "http_types.hpp"

enum ActionType
{
    ACTION_STATIC_FILE,
    ACTION_DIRECTORY,
    ACTION_CGI,
    ACTION_UPLOAD,
    ACTION_DELETE,
    ACTION_ERROR
};

enum StatusCodes
{
    OK = 200,
    CREATED = 201,
    NO_CONTENT = 204,
    MOVED_PERMANENTLY = 301,
    BAD_REQUEST = 400,
    FORBIDDEN = 403,
    NOT_FOUND = 404,
    METHOD_NOT_ALLOWED = 405,
    BODY_TOO_LONG = 413,
    INTERNAL_SERVER_ERROR = 500,
    BAD_GATEWAY = 502,
    GATEWAY_TIMEOUT = 504,
    STATIC_FILE,
    DIRECTORY,
    CGI,
    UPLOAD,
    REDIRECT,
    DELETE
};

class Decision
{
public:
    ActionType action_type;
    int status_code;
    std::string resolved_path;

    Decision();
      static Decision decide(const Request& request, const ServerConfig& selected_server,
                           const LocationConfig& selected_location, const std::string& url_path);
    static const char* actionTypeToString(ActionType action_type);


private:
    static bool isCgiExtension(const std::string& ext,const LocationConfig& loc,const ServerConfig& server); // malak adds this to solve location issue
    static Decision makeErrorDecision(int status_code);
    static Decision makeActionDecision(ActionType action_type);
    static bool isMethodAllowed(const LocationConfig& location, const std::string& method);
    static bool isBodyTooLarge(const Request& request, const ServerConfig& server, const LocationConfig& location);
    static bool isUploadRequest(const Request& request, const LocationConfig& location);
    static std::string detectExtension(const std::string& path);
    static std::string resolvePath(const LocationConfig& loc, const std::string& url_path);
    static std::string joinPaths(const std::string& a, const std::string& b);
};

#endif
