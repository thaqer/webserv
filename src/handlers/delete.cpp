/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   delete.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: tbaniatt <tbaniatt@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/03/05 20:57:44 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/05/01 02:43:01 by tbaniatt         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "handler.hpp"

DeleteHandler::DeleteHandler(const Request& request, const LocationConfig& location,
                             const ServerConfig& server, const std::string& resolved_path)
    : AHandler(request, location, server, resolved_path) {}

bool DeleteHandler::isForbiddenErrno(int err) const
{
    return (err == EACCES || err == EPERM || err == EISDIR);
}

bool DeleteHandler::isNotFoundErrno(int err) const
{
    return (err == ENOENT || err == ENOTDIR);
}

ActionResult DeleteHandler::handle()
{
    struct stat st;

    if (stat(resolved_path.c_str(), &st) != 0)
    {
        //errno is a global variable containing the error code from system calls
        // from stat and unlink
        if (isForbiddenErrno(errno))
            return sendError(FORBIDDEN);
        if (isNotFoundErrno(errno))
            return sendError(404);
        return sendError(INTERNAL_SERVER_ERROR);
    }

    if (!S_ISREG(st.st_mode))
        return sendError(FORBIDDEN);

    if (unlink(resolved_path.c_str()) == 0)
    {
        ActionResult result;
        result.status = NO_CONTENT;
        result.use_file = false;
        return result;
    }

    if (isForbiddenErrno(errno))
        return sendError(FORBIDDEN);
    if (isNotFoundErrno(errno))
        return sendError(404);

    return sendError(INTERNAL_SERVER_ERROR);
}

/*
stat() path
 ├─ not found  -> 404
 ├─ forbidden  -> 403
 └─ exists
      ├─ not regular file -> 403
      └─ regular file
            ├─ unlink success -> 204 No Content
            └─ unlink fail
                  ├─ forbidden -> 403
                  ├─ not found -> 404
                  └─ other -> 500
*/