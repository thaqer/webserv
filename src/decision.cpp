#include "decision.hpp"
#include <sys/stat.h>
#include <cerrno>
#include <unistd.h>

Decision::Decision(): action_type(ACTION_ERROR), status_code(INTERNAL_SERVER_ERROR) {}

Decision Decision::makeErrorDecision(int status_code)
{
    Decision decision;
    decision.action_type = ACTION_ERROR;
    decision.status_code = status_code;
    return decision;
}

Decision Decision::makeActionDecision(ActionType action_type)
{
    Decision decision;
    decision.action_type = action_type;
    decision.status_code = OK;
    return decision;
}

bool Decision::isMethodAllowed(const LocationConfig& location, const std::string& method)
{
    if (method != "GET" && method != "POST" && method != "DELETE" && method != "HEAD")
        return false;

    if (location.allowed_methods.empty())
        return true;

    std::size_t i = 0;
    while (i < location.allowed_methods.size())
    {
        if (location.allowed_methods[i] == method)
            return true;
        if (method == "HEAD" && location.allowed_methods[i] == "GET")
            return true;
        ++i;
    }
    return false;
}

bool Decision::isBodyTooLarge(const Request& request, const ServerConfig& server, const LocationConfig& location)
{
    if (request.method != "POST")
        return false;

    std::size_t max_body_size = location.max_body_size;
    if (max_body_size == 0)
        max_body_size = server.client_max_body_size;

    if (max_body_size == 0)
        return false;
    return request.body_size > max_body_size;
}

bool Decision::isUploadRequest(const Request& request, const LocationConfig& location)
{
    if (request.method != "POST")
        return false;
    if (location.upload_enabled)
        return true;
    return !location.upload_path.empty();
}

std::string Decision::detectExtension(const std::string& path)
{
    std::string::size_type slash = path.find_last_of('/');
    std::string::size_type dot = path.find_last_of('.');

    if (dot == std::string::npos)
        return "";
    if (slash != std::string::npos && dot < slash)
        return "";
    return path.substr(dot);
}

const char* Decision::actionTypeToString(ActionType action_type)
{
    switch (action_type)
    {
        case ACTION_STATIC_FILE:
            return "STATIC_FILE";
        case ACTION_DIRECTORY:
            return "DIRECTORY";
        case ACTION_CGI:
            return "CGI";
        case ACTION_UPLOAD:
            return "UPLOAD";
        case ACTION_DELETE:
            return "DELETE";
        case ACTION_ERROR:
            return "ERROR";
    }
    return "ERROR";
}
// old decide() before malak moved resolvePath into it — replaced by the version below (daniah)

Decision Decision::decide(const Request& request, const ServerConfig& selected_server,
                          const LocationConfig& selected_location, const std::string& url_path) // i also change the signature you could find the first one commented in the
{
    std::string resolved_path = resolvePath(selected_location, url_path); 
    if (!isMethodAllowed(selected_location, request.method))
        return makeErrorDecision(405);
    if (isBodyTooLarge(request, selected_server, selected_location))
        return makeErrorDecision(BODY_TOO_LONG);

    // Support CGI PATH_INFO: /script.py/extra should execute script.py.
    struct stat st;
    if (stat(resolved_path.c_str(), &st) != 0)
    {
        std::string candidate = resolved_path;
        std::string::size_type cut = candidate.size();
        while (cut > 0)
        {
            cut = candidate.rfind('/', cut - 1);
            if (cut == std::string::npos || cut == 0)
                break;

            struct stat candidate_st;
            std::string candidate_path = candidate.substr(0, cut);
            if (stat(candidate_path.c_str(), &candidate_st) == 0 &&
                S_ISREG(candidate_st.st_mode))
            {
                std::string extension = detectExtension(candidate_path);
                if (!extension.empty() && isCgiExtension(extension, selected_location, selected_server))
                {
                    resolved_path = candidate_path;
                    break;
                }
            }
        }
    }

    /*
    POST request decision flow:

    1. Check if the target path is a real regular file.

    2. If the target is a real file:
       - Check if the file extension is configured as CGI.

    3. If the file is CGI:
       - Check if the CGI interpreter is executable.
       - Check if the CGI script is readable.
       - If both are valid:
           -> ACTION_CGI
       - Otherwise:
           -> 403 Forbidden

    4. If the file is NOT CGI:
       - Check if upload is enabled for this location.
       - If upload is enabled:
           -> ACTION_UPLOAD
       - Otherwise:
           -> 403 Forbidden
    */
    if (request.method == "POST")
    {
        struct stat post_st;
        if (stat(resolved_path.c_str(), &post_st) == 0 && S_ISREG(post_st.st_mode))
        {
            std::string extension = detectExtension(resolved_path);
            bool is_cgi_extension = !extension.empty() && isCgiExtension(extension, selected_location, selected_server);

            if (is_cgi_extension)
            {
                std::string interpreter;
                std::map<std::string, std::string>::const_iterator loc_it = selected_location.cgi_extension.find(extension);
                if (loc_it != selected_location.cgi_extension.end())
                    interpreter = loc_it->second;
                else
                {
                    std::map<std::string, std::string>::const_iterator srv_it = selected_server.cgi_extension.find(extension);
                    if (srv_it != selected_server.cgi_extension.end())
                        interpreter = srv_it->second;
                }
                if (access(interpreter.c_str(), X_OK) == 0 && access(resolved_path.c_str(), R_OK) == 0)
                {
                    Decision d = makeActionDecision(ACTION_CGI);
                    d.resolved_path = resolved_path;
                    return d;
                }
                return makeErrorDecision(FORBIDDEN);
            }
        }

        if (isUploadRequest(request, selected_location))
        {
            Decision d = makeActionDecision(ACTION_UPLOAD);
            d.resolved_path = resolved_path;
            return d;
        }
        return makeErrorDecision(FORBIDDEN);
    }

    if (stat(resolved_path.c_str(), &st) != 0)
    {
        if (errno == EACCES)
            return makeErrorDecision(FORBIDDEN);
        return makeErrorDecision(404);
    }

    if (request.method == "DELETE")
    {
        Decision d = makeActionDecision(ACTION_DELETE);
        d.resolved_path = resolved_path;
        return d;
    }

    if (S_ISDIR(st.st_mode))
    {
        Decision d = makeActionDecision(ACTION_DIRECTORY);
        d.resolved_path = resolved_path;
        return d;
    }
    if (S_ISREG(st.st_mode))
    {
        std::string extension = detectExtension(resolved_path);
        if (!extension.empty() && isCgiExtension(extension, selected_location, selected_server)) // change here the origin code is apove
        {
            Decision d = makeActionDecision(ACTION_CGI);
            d.resolved_path = resolved_path;
            return d;
        }
        Decision d = makeActionDecision(ACTION_STATIC_FILE);
        d.resolved_path = resolved_path;
        return d;
    }
    return makeErrorDecision(404);
}


std::string Decision::joinPaths(const std::string& a, const std::string& b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (a[a.size() - 1] == '/' && b[0] == '/') return a + b.substr(1);
    if (a[a.size() - 1] != '/' && b[0] != '/') return a + "/" + b;
    return a + b;
}

std::string Decision::resolvePath(const LocationConfig& loc, const std::string& url_path)
{
    std::string suffix = url_path;
    if (url_path.size() >= loc.path_prefix.size())
        suffix = url_path.substr(loc.path_prefix.size());
    if (suffix.empty() || suffix[0] != '/')
        suffix = "/" + suffix;
    return joinPaths(loc.root, suffix);
}
bool Decision::isCgiExtension(const std::string& ext,
                          const LocationConfig& loc,
                          const ServerConfig& server)
{
    if (loc.cgi_extension.find(ext) != loc.cgi_extension.end())
        return true;

    if (server.cgi_extension.find(ext) != server.cgi_extension.end())
        return true;

    return false;
}
