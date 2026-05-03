/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cgi.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malsharq <malsharq@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/01 00:37:48 by tbaniatt          #+#    #+#             */
/*   Updated: 2026/05/02 17:55:48 by malsharq         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include "handler.hpp"
#include "Client.hpp"
#include <sstream>
#include <poll.h>

CgiHandler::CgiHandler(const Request& request, const LocationConfig& location,
                       const ServerConfig& server, const std::string& resolved_path)
    : AHandler(request, location, server, resolved_path) {}

ActionResult CgiHandler::makeErrorResult(int status, const std::string& body) const
{
    ActionResult result;
    result.status = status;
    result.use_file = false;
    result.body = body;
    return result;
}

std::string CgiHandler::getExtension(const std::string& path) const
{
    std::size_t dot = path.find_last_of('.');
    if (dot == std::string::npos)
        return "";
    return path.substr(dot);
}

std::string CgiHandler::sizeToString(std::size_t value) const
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string CgiHandler::intToString(int value) const
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string CgiHandler::trimSpaces(const std::string& value) const
{
    std::size_t begin = 0;
    std::size_t end = value.size();

    while (begin < end && std::isspace(static_cast<unsigned char>(value[begin])) != 0)
        ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0)
        --end;
    return value.substr(begin, end - begin);
}

bool CgiHandler::equalsIgnoreCase(const std::string& left, const std::string& right) const
{
    if (left.size() != right.size())
        return false;

    std::size_t i = 0;
    while (i < left.size())
    {
        unsigned char a = static_cast<unsigned char>(left[i]);
        unsigned char b = static_cast<unsigned char>(right[i]);
        if (std::tolower(a) != std::tolower(b))
            return false;
        ++i;
    }
    return true;
}

std::string CgiHandler::getHeaderValue(const std::map<std::string, std::string>& headers, const std::string& key) const
{
    std::map<std::string, std::string>::const_iterator it = headers.begin();
    while (it != headers.end())
    {
        if (equalsIgnoreCase(it->first, key))
            return it->second;
        ++it;
    }
    return "";
}

std::string CgiHandler::toCgiHeaderName(const std::string& header_key) const
{
    std::string result = "HTTP_";
    result.reserve(5 + header_key.size());

    std::size_t i = 0;
    while (i < header_key.size())
    {
        unsigned char c = static_cast<unsigned char>(header_key[i]);
        if (std::isalnum(c) != 0)
            result.push_back(static_cast<char>(std::toupper(c)));
        else
            result.push_back('_');
        ++i;
    }
    return result;
}

int CgiHandler::parseStatusCode(const std::string& value) const
{
    std::istringstream iss(value);
    int status = 0;
    iss >> status;
    if (iss.fail() || status < 100 || status > 599)
        return 0;
    return status;
}

std::vector<std::string> CgiHandler::buildEnvStrings(const std::map<std::string, std::string>& env) const
{
    std::vector<std::string> out;
    for (std::map<std::string, std::string>::const_iterator it = env.begin(); it != env.end(); ++it)
        out.push_back(it->first + "=" + it->second);
    return out;
}

char** CgiHandler::toCEnvp(std::vector<std::string>& env_strings) const
{
    char** envp = new char*[env_strings.size() + 1];
    std::size_t i = 0;
    while (i < env_strings.size())
    {
        envp[i] = const_cast<char*>(env_strings[i].c_str());
        ++i;
    }
    envp[env_strings.size()] = 0;
    return envp;
}

void CgiHandler::fillCgiEnv(std::map<std::string, std::string>& env) const
{
    env["GATEWAY_INTERFACE"] = "CGI/1.1";
    env["REQUEST_METHOD"] = request.method;
    env["SCRIPT_FILENAME"] = resolved_path;

    std::string script_name = request.url_path;
    std::string path_info;
    std::string ext = getExtension(resolved_path);
    if (!ext.empty())
    {
        std::string::size_type ext_pos = request.url_path.find(ext);
        if (ext_pos != std::string::npos)
        {
            std::string::size_type script_end = ext_pos + ext.size();
            script_name = request.url_path.substr(0, script_end);
            if (request.url_path.size() > script_end)
                path_info = request.url_path.substr(script_end);
        }
    }

    env["SCRIPT_NAME"] = script_name;
    if (!path_info.empty())
        env["PATH_INFO"] = path_info;
    env["REQUEST_URI"] = request.uri.empty() ? request.url_path : request.uri;
    env["QUERY_STRING"] = request.query;
    env["SERVER_PROTOCOL"] = request.version.empty() ? "HTTP/1.1" : request.version;
    env["DOCUMENT_ROOT"] = location.root;

    if (request.connection_port > 0)
        env["SERVER_PORT"] = intToString(request.connection_port);

    std::string host = getHeaderValue(request.headers, "Host");
    if (!host.empty())
    {
        std::string::size_type colon = host.find(':');
        if (colon == std::string::npos)
            env["SERVER_NAME"] = host;
        else
            env["SERVER_NAME"] = host.substr(0, colon);
    }

    if (request.method == "POST" || request.method == "PUT")
    {
        std::size_t content_length = request.body.size();
        if (content_length == 0 && request.body_size > 0)
            content_length = request.body_size;
        env["CONTENT_LENGTH"] = sizeToString(content_length);

        std::string content_type = getHeaderValue(request.headers, "Content-Type");
        if (!content_type.empty())
            env["CONTENT_TYPE"] = content_type;
    }

    std::map<std::string, std::string>::const_iterator it = request.headers.begin();
    while (it != request.headers.end())
    {
        if (!equalsIgnoreCase(it->first, "Content-Type") && !equalsIgnoreCase(it->first, "Content-Length"))
            env[toCgiHeaderName(it->first)] = it->second;
        ++it;
    }
}

void CgiHandler::parseCgiOutput(const std::string& output, ActionResult& result) const
{
    result.status = OK;
    result.body.clear();

    std::size_t separator_pos = output.find("\r\n\r\n");
    std::size_t separator_size = 4;
    if (separator_pos == std::string::npos)
    {
        separator_pos = output.find("\n\n");
        separator_size = 2;
    }

    if (separator_pos == std::string::npos)
    {
        result.body = output;
        return;
    }

    std::string header_block = output.substr(0, separator_pos);
    result.body = output.substr(separator_pos + separator_size);

    std::istringstream headers_stream(header_block);
    std::string line;
    while (std::getline(headers_stream, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.empty())
            continue;

        std::size_t colon = line.find(':');
        if (colon == std::string::npos)
            continue;

        std::string key = trimSpaces(line.substr(0, colon));
        std::string value = trimSpaces(line.substr(colon + 1));
        if (key.empty())
            continue;

        if (equalsIgnoreCase(key, "Status"))
        {
            int parsed_status = parseStatusCode(value);
            if (parsed_status != 0)
                result.status = parsed_status;
            continue;
        }
        result.headers[key] = value;
    }
}

ActionResult CgiHandler::handle()
{
    return makeErrorResult(INTERNAL_SERVER_ERROR, "CGI must be handled asynchronously");
}

/*
start()
  |── find CGI interpreter
  ├── create pipes
  ├── make parent pipe ends non-blocking
  ├── fork()
  ├── child prepares and execve()s CGI
  └── parent stores CGI job info
*/

int CgiHandler::start(CgiJob& job, std::vector<int> listen_fds)
{
    std::string ext = getExtension(resolved_path);
    std::map<std::string, std::string>::const_iterator it = location.cgi_extension.find(ext);

    if (it == location.cgi_extension.end())
        return false;

    const std::string& interpreter = it->second;

    int in_pipe[2];
    int out_pipe[2];

    if (pipe(in_pipe) != 0)
        return false;

    if (pipe(out_pipe) != 0)
    {
        close(in_pipe[0]);
        close(in_pipe[1]);
        return false;
    }

    fcntl(in_pipe[1], F_SETFL, fcntl(in_pipe[1], F_GETFL) | O_NONBLOCK);
    fcntl(out_pipe[0], F_SETFL, fcntl(out_pipe[0], F_GETFL) | O_NONBLOCK);

    pid_t pid = fork();

    if (pid < 0)
    {
        close(in_pipe[0]);
        close(in_pipe[1]);
        close(out_pipe[0]);
        close(out_pipe[1]);
        return false;
    }

    if (pid == 0)
    {
        for (size_t i = 0; i < listen_fds.size(); ++i)
            close(listen_fds[i]);
        dup2(in_pipe[0], STDIN_FILENO);
        dup2(out_pipe[1], STDOUT_FILENO);

        close(in_pipe[1]);
        close(out_pipe[0]);
        close(in_pipe[0]);
        close(out_pipe[1]);
        close(job.client_fd);

        std::string::size_type slash = resolved_path.find_last_of('/');
        std::string script_dir = (slash != std::string::npos) ? resolved_path.substr(0, slash) : ".";
        std::string script_file = (slash != std::string::npos) ? resolved_path.substr(slash + 1) : resolved_path;
        if (chdir(script_dir.c_str()) < 0)
            _exit(1);

        std::map<std::string, std::string> env;
        fillCgiEnv(env);

        std::vector<std::string> env_strings = buildEnvStrings(env);
        char** envp = toCEnvp(env_strings);

        char* argv[3];
        argv[0] = const_cast<char*>(interpreter.c_str());
        argv[1] = const_cast<char*>(script_file.c_str());
        argv[2] = NULL;

        execve(argv[0], argv, envp);
        _exit(1);
    }

    close(in_pipe[0]);
    close(out_pipe[1]);

    job.pid = pid;
    job.stdin_fd = in_pipe[1];
    job.stdout_fd = out_pipe[0];

    job.input = request.body;
    job.written = 0;
    job.done = false;
    return true;
}

void CgiHandler::process(CgiJob& job, int fd, short events)
{
    if (fd == job.stdin_fd && (events & (POLLOUT | POLLHUP | POLLERR)))
    {
        // If the pipe errored/hung up, stop trying to write.
        if (events & (POLLHUP | POLLERR))
        {
            close(job.stdin_fd);
        }
        else
        {
            ssize_t n = write(job.stdin_fd,job.input.data() + job.written,job.input.size() - job.written);
            if (n > 0)
                job.written += n;

            if (job.written == job.input.size() || n < 0)
            {
                close(job.stdin_fd);
            }
        }
    }

    if (fd == job.stdout_fd && (events & (POLLIN | POLLHUP | POLLERR)))
    {
        // Read until EAGAIN (non-blocking). This also handles the common case
        // where the child exits and poll reports POLLHUP without POLLIN.
        while (job.stdout_fd >= 0)
        {
            char buf[4096];
            ssize_t n = read(job.stdout_fd, buf, sizeof(buf));

            if (n > 0)
            {
                job.output.append(buf, n);
                continue;
            }

            if (n == 0)
            {
                close(job.stdout_fd);
                job.done = true;
                return ;
            }
            break;
        }
    }
}
