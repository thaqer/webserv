/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   static_file.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tbaniatt <tbaniatt@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/04 20:20:08 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/05/01 02:59:32 by tbaniatt         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "handler.hpp"

#include <cctype>

static std::string mimeFromPath(const std::string& path)
{
    std::string::size_type dot = path.rfind('.');
    if (dot == std::string::npos)
        return "application/octet-stream";
    std::string ext = path.substr(dot + 1);
    for (std::size_t i = 0; i < ext.size(); ++i)
        ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
    if (ext == "html" || ext == "htm") return "text/html; charset=UTF-8";
    if (ext == "css")                  return "text/css";
    if (ext == "js")                   return "application/javascript";
    if (ext == "json")                 return "application/json";
    if (ext == "png")                  return "image/png";
    if (ext == "jpg" || ext == "jpeg") return "image/jpeg";
    if (ext == "gif")                  return "image/gif";
    if (ext == "ico")                  return "image/x-icon";
    if (ext == "svg")                  return "image/svg+xml";
    if (ext == "txt")                  return "text/plain";
    if (ext == "pdf")                  return "application/pdf";
    if (ext == "zip")                  return "application/zip";
    return "application/octet-stream";
}

ActionResult::ActionResult(): status(INTERNAL_SERVER_ERROR), use_file(false) {}

AHandler::AHandler(const Request& request, const LocationConfig& location,
                   const ServerConfig& server, const std::string& resolved_path)
    : request(request), location(location), server(server), resolved_path(resolved_path) {}

AHandler::~AHandler() {}

ActionResult AHandler::sendError(int status) const
{
    ActionResult result;
    result.status = status;
    result.use_file = false;
    return result;
}

StaticFileHandler::StaticFileHandler(const Request& request, const LocationConfig& location,
                                     const ServerConfig& server, const std::string& resolved_path)
    : AHandler(request, location, server, resolved_path) {}

bool StaticFileHandler::isForbiddenErrno(int err) const
{
    return (err == EACCES || err == EPERM || err == EISDIR);
}

bool StaticFileHandler::isNotFoundErrno(int err) const
{
    return (err == ENOENT || err == ENOTDIR);
}

ActionResult StaticFileHandler::handle()
{
    int fd = open(resolved_path.c_str(), O_RDONLY);
    if (fd < 0)
    {
        if (isForbiddenErrno(errno))
            return sendError(FORBIDDEN);
        if (isNotFoundErrno(errno))
            return sendError(404);
        return sendError(INTERNAL_SERVER_ERROR);
    }

    struct stat st;
    if (fstat(fd, &st) != 0)
    {
        close(fd);
        return sendError(INTERNAL_SERVER_ERROR);
    }
    if (!S_ISREG(st.st_mode))
    {
        close(fd);
        return sendError(FORBIDDEN);
    }

    ActionResult result;
    result.status = OK;
    result.use_file = false;
    result.headers["Content-Type"] = mimeFromPath(resolved_path);

    char buf[8192];
    while (true)
    {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n > 0)
            result.body.append(buf, static_cast<std::size_t>(n));
        else if (n == 0)
            break;
        else
        {
            close(fd);
            return sendError(INTERNAL_SERVER_ERROR);
        }
    }

    if (close(fd) != 0)
        return sendError(INTERNAL_SERVER_ERROR);

    return result;
}

/*
1. open() the file
2. if open fails:
      403 permission
      404 not found
      500 other error

3. fstat() the opened fd
4. if not regular file:
      403

5. read the full file into result.body
6. set Content-Type from extension
7. return 200 OK
 */
