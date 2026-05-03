#ifndef CGIJOB_HPP
#define CGIJOB_HPP

#include <string>
#include <ctime>
#include <sys/types.h>
#include "http_response.hpp"
#include "config.hpp"
#include "http_request.hpp"

class CgiHandler;   // forward declaration — full header included in CgiManager
class LocationConfig;
class ServerConfig;

// ── In-flight CGI job tracked across poll iterations ─────────────────────────
struct CgiJob
{
    int client_fd;   // who is waiting for result
    pid_t pid;
    int stdin_fd;
    int stdout_fd;
    std::string input;
    size_t written;
    std::string output;
    bool done;

    const LocationConfig* loc;
    const ServerConfig*   cfg;
    std::string           path;
    HttpRequest           req;
};
#endif
