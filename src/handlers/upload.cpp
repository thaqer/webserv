/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   upload.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tbaniatt <tbaniatt@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/07 11:47:00 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/05/01 03:21:45 by tbaniatt         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "handler.hpp"

UploadHandler::UploadHandler(const Request& request, const LocationConfig& location,
                             const ServerConfig& server, const std::string& resolved_path)
    : AHandler(request, location, server, resolved_path) {}

bool UploadHandler::isForbiddenErrno(int err) const
{
    return (err == EACCES || err == EPERM || err == EISDIR || err == ENOTDIR);
}

std::string UploadHandler::joinPaths(const std::string& left, const std::string& right) const
{
    if (left.empty())
        return right;
    if (right.empty())
        return left;
    if (left[left.size() - 1] == '/' && right[0] == '/')
        return left + right.substr(1);
    if (left[left.size() - 1] != '/' && right[0] != '/')
        return left + "/" + right;
    return left + right;
}

std::string UploadHandler::basenameFromUrlPath(const std::string& url_path) const
{
    if (url_path.empty())
        return "upload.bin";

    std::string::size_type end = url_path.size();
    while (end > 0 && url_path[end - 1] == '/')
        --end;
    if (end == 0)
        return "upload.bin";

    std::string::size_type slash = url_path.rfind('/', end - 1);
    std::string name;
    if (slash == std::string::npos)
        name = url_path.substr(0, end);
    else
        name = url_path.substr(slash + 1, end - (slash + 1));

    if (name.empty() || name == "." || name == "..")
        return "upload.bin";
    return name;
}

std::string UploadHandler::directoryFromPath(const std::string& path) const
{
    std::string::size_type slash = path.find_last_of('/');
    if (slash == std::string::npos)
        return ".";
    if (slash == 0)
        return "/";
    return path.substr(0, slash);
}

bool UploadHandler::ensureDirectoryExists(const std::string& dir) const
{
    if (dir.empty())
        return false;

    struct stat st;
    if (stat(dir.c_str(), &st) == 0)
        return S_ISDIR(st.st_mode);

    if (mkdir(dir.c_str(), 0755) == 0)
        return true;

    return errno == EEXIST;
}

std::string UploadHandler::sanitizeFilename(const std::string& raw_name) const
{
    if (raw_name.empty())
        return "";

    std::string name = raw_name;
    std::string::size_type slash = name.find_last_of("/\\");
    if (slash != std::string::npos)
        name = name.substr(slash + 1);

    if (name.empty() || name == "." || name == "..")
        return "";
    return name;
}

std::string UploadHandler::extractMultipartFilename(const std::string& body) const
{
    std::string::size_type pos = body.find("filename=\"");
    if (pos == std::string::npos)
        return "";

    pos += 10; // strlen("filename=\"")
    std::string::size_type end = body.find('"', pos);
    if (end == std::string::npos || end <= pos)
        return "";

    return sanitizeFilename(body.substr(pos, end - pos));
}

ActionResult UploadHandler::handle()
{
    if (request.body.empty())
        return sendError(BAD_REQUEST);

    std::string target_dir = location.upload_path;
    if (target_dir.empty())
    {
        target_dir = directoryFromPath(resolved_path);
    }
    else if (target_dir[0] != '/')
    {
        std::string base_root = location.root.empty() ? server.root : location.root;
        if (!base_root.empty())
            target_dir = joinPaths(base_root, target_dir);
    }

    if (!ensureDirectoryExists(target_dir))
    {
        if (isForbiddenErrno(errno))
            return sendError(FORBIDDEN);
        return sendError(INTERNAL_SERVER_ERROR);
    }

    std::string file_name = extractMultipartFilename(request.body);
    if (file_name.empty())
        file_name = basenameFromUrlPath(request.url_path);
    std::string target_path = joinPaths(target_dir, file_name);

    int fd = open(target_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
    {
        if (isForbiddenErrno(errno))
            return sendError(FORBIDDEN);
        return sendError(INTERNAL_SERVER_ERROR);
    }

    std::size_t written = 0;
    while (written < request.body.size())
    {
        ssize_t count = write(fd, request.body.data() + written, request.body.size() - written);
        if (count > 0)
            written += static_cast<std::size_t>(count);
        else if (count < 0 && errno == EINTR)
            continue;
        else
        {
            close(fd);
            return sendError(INTERNAL_SERVER_ERROR);
        }
    }

    if (close(fd) != 0)
        return sendError(INTERNAL_SERVER_ERROR);

    ActionResult result;
    result.status = CREATED;
    result.use_file = false;
    result.body = "uploaded to " + target_path + "\n";
    result.headers["Content-Type"] = "text/plain; charset=UTF-8";
    return result;
}

/*
 * UploadHandler behavior summary:
 *
 * 1) Reject empty request body
 *    - If request.body is empty:
 *        -> 400 Bad Request
 *
 * 2) Decide the upload target directory
 *    - If location.upload_path is set:
 *        -> use it as the upload directory
 *    - If location.upload_path is empty:
 *        -> use the directory part of resolved_path
 *
 * 3) Handle relative upload_path
 *    - If upload_path is relative, attach it to:
 *        -> location.root if it exists
 *        -> otherwise server.root
 *
 * 4) Ensure the upload directory exists
 *    - If the directory already exists:
 *        -> continue only if it is really a directory
 *    - If it does not exist:
 *        -> try to create it with mkdir(..., 0755)
 *    - If creation/access fails:
 *        -> 403 Forbidden for permission/path errors
 *        -> 500 Internal Server Error for other errors
 *
 * 5) Choose the output filename
 *    - First try to extract filename="..." from multipart/form-data body
 *    - Sanitize the extracted filename by removing any path parts
 *    - If no multipart filename is found:
 *        -> use the basename from request.url_path
 *    - If the URL name is empty, "." or "..":
 *        -> fallback to "upload.bin"
 *
 * 6) Build the final target path
 *    - target_path = target_dir + "/" + file_name
 *
 * 7) Open the output file
 *    - Open with:
 *        O_WRONLY | O_CREAT | O_TRUNC
 *    - This means:
 *        write only
 *        create the file if it does not exist
 *        overwrite the file if it already exists
 *    - File permissions are 0644
 *
 * 8) Write the request body to the file
 *    - Write until all bytes from request.body are written
 *    - Handles partial writes by continuing from the last written position
 *    - If write is interrupted by EINTR:
 *        -> retry
 *    - If write fails for another reason:
 *        -> close fd and return 500
 *
 * 9) Close the file
 *    - If close() fails:
 *        -> 500 Internal Server Error
 *
 * 10) Return success
 *    - On success:
 *        -> 201 Created
 *        -> response body: "uploaded to <target_path>\n"
 *        -> Content-Type: text/plain; charset=UTF-8
 *
 * Important note:
 * - This handler saves the full request.body.
 * - Raw body uploads work correctly.
 * - For multipart/form-data, it extracts the filename, but it does not remove
 *   multipart boundaries/headers from the saved file content.
 */