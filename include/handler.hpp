/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   handler.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tbaniatt <tbaniatt@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/03 21:14:25 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/05/01 00:39:03 by tbaniatt         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HANDLER_HPP
#define HANDLER_HPP

#include <string>
#include <vector>
#include <map>

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <algorithm>
#include <cctype>
#include <sys/wait.h>
#include <cstdlib>
#include "CgiJob.hpp"
#include "config.hpp"
#include "http_types.hpp"
#include "decision.hpp"

class ActionResult {
public:
    int status;                      // 200/204/403/404/500...
    std::string body;                // generated content or loaded static-file bytes
    std::string file_path_to_send;   // for static files (let response layer stream it)
    std::map<std::string,std::string> headers; // optional hints (Content-Type, Location, etc.)
    bool use_file;                   // true => response layer sends file_path_to_send

    ActionResult();
};

class AHandler
{
protected:
    const Request& request;
    const LocationConfig& location;
    const ServerConfig& server;
    std::string resolved_path;

public:
    AHandler(const Request& request, const LocationConfig& location,
             const ServerConfig& server, const std::string& resolved_path);
    virtual ~AHandler();
    virtual ActionResult handle() = 0;

protected:
    ActionResult sendError(int status) const;
};

class StaticFileHandler : public AHandler
{
public:
    StaticFileHandler(const Request& request, const LocationConfig& location,
                      const ServerConfig& server, const std::string& resolved_path);
    virtual ActionResult handle();

private:
    bool isForbiddenErrno(int err) const;
    bool isNotFoundErrno(int err) const;
};

class DirectoryHandler : public AHandler
{
public:
    DirectoryHandler(const Request& request, const LocationConfig& location,
                     const ServerConfig& server, const std::string& resolved_path);
    virtual ActionResult handle();

private:
    std::string joinPaths(const std::string& left, const std::string& right) const;
    bool statIsDirectory(const std::string& path) const;
    std::string escapeHtml(const std::string& value) const;
    bool isUnreservedUriChar(unsigned char c) const;
    std::string encodeUriComponent(const std::string& value) const;
    ActionResult generateAutoindex() const;
};

class DeleteHandler : public AHandler
{
public:
    DeleteHandler(const Request& request, const LocationConfig& location,
                  const ServerConfig& server, const std::string& resolved_path);
    virtual ActionResult handle();

private:
    bool isForbiddenErrno(int err) const;
    bool isNotFoundErrno(int err) const;
};

class UploadHandler : public AHandler
{
public:
    UploadHandler(const Request& request, const LocationConfig& location,
                  const ServerConfig& server, const std::string& resolved_path);
    virtual ActionResult handle();

private:
    bool isForbiddenErrno(int err) const;
    std::string joinPaths(const std::string& left, const std::string& right) const;
    std::string basenameFromUrlPath(const std::string& url_path) const;
    std::string directoryFromPath(const std::string& path) const;
    bool ensureDirectoryExists(const std::string& dir) const;
    std::string extractMultipartFilename(const std::string& body) const;
    std::string sanitizeFilename(const std::string& raw_name) const;
};

class CgiHandler : public AHandler
{
public:
    struct LaunchResult {
        pid_t pid;
        int   stdin_fd;   // write end of child's stdin pipe (parent side)
        int   stdout_fd;  // read end of child's stdout pipe (parent side)
        bool  ok;
    };

    CgiHandler(const Request& request, const LocationConfig& location,
               const ServerConfig& server, const std::string& resolved_path);
    virtual ActionResult handle(); // legacy blocking path — unused in async flow

    int start(CgiJob& job, std::vector<int> listen_fds);
    void process(CgiJob& job, int fd, short events);

    // Non-blocking launch: fork + pipes only, caller drives I/O via poll
    LaunchResult launch() const;

    // Parse finished CGI output into an ActionResult (no instance state used)
    void parseCgiOutput(const std::string& output, ActionResult& result) const;

private:
    ActionResult makeErrorResult(int status, const std::string& body) const;
    std::string getExtension(const std::string& path) const;
    std::string sizeToString(std::size_t value) const;
    std::string intToString(int value) const;
    std::string trimSpaces(const std::string& value) const;
    bool equalsIgnoreCase(const std::string& left, const std::string& right) const;
    std::string getHeaderValue(const std::map<std::string, std::string>& headers, const std::string& key) const;
    std::string toCgiHeaderName(const std::string& header_key) const;
    int parseStatusCode(const std::string& value) const;
    std::vector<std::string> buildEnvStrings(const std::map<std::string,std::string>& env) const;
    char** toCEnvp(std::vector<std::string>& env_strings) const;
    void fillCgiEnv(std::map<std::string, std::string>& env) const;
};


#endif
