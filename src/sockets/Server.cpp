#include "Server.hpp"
#include "decision.hpp"
#include <cerrno>
#include <cstdlib>
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>


// ── constructors / destructor ─────────────────────────────────────────────────

Server::Server()
    : socketManager(_servers)
{}

Server::Server(const ConfigParser& config)
    : _servers(config._servers),
      socketManager(_servers)
{
    pollfd pfd;
    _listenFds = socketManager.getFds();
    for (std::size_t i = 0; i < _servers.size(); ++i)
    {
        pfd.fd      = _listenFds[i];
        pfd.events  = POLLIN;
        pfd.revents = 0;
        _pollFds.push_back(pfd);
    }
}

Server::Server(const Server& other)
    : _servers(other._servers),
      socketManager(_servers)
{
    _pollFds = other._pollFds;
}

Server& Server::operator=(const Server& other)
{
    if (this != &other)
        _servers = other._servers;
    return *this;
}

Server::~Server()
{
    errorfun();
}


// ── main event loop ───────────────────────────────────────────────────────────

void Server::run()
{
    int ret;
    int timeout;

    timeout = 500;
    while (server_running)
    {
        if (_pollFds.empty())
        {
            std::cerr << "webserv: no fds to poll — exiting\n";
            return;
        }
        ret = poll(_pollFds.data(),static_cast<nfds_t>(_pollFds.size()), timeout);
        if (ret < 0)
        {
            if (errno == EINTR)
                continue;
            std::cerr << "poll() error\n";
            return;
        }
        if (ret == 0)
        {
            checkTimeouts();
            continue;
        }
        if(!checkEvents(ret))
            return ; 
        checkTimeouts();
    }
}

int Server::checkEvents(int ret)
{
    int fd;
    int rev;

    std::size_t remaining = static_cast<std::size_t>(ret);
    for (size_t i = 0; i < _pollFds.size() && remaining > 0; i++)
    {
        if (_pollFds[i].revents == 0)
            continue;
        remaining--;
        fd = _pollFds[i].fd;
        rev = _pollFds[i].revents;
        if (isServerFd(fd))
        {
            if (rev & POLLIN)
                acceptConnection(fd);
            if (rev & (POLLHUP | POLLERR))
            {
                std::cerr << "Error on listening socket" << std::endl;
                errorfun();
                return 0;
            }
        }   
        else
        {
            handleNonServerEvent(i);
            if (i < _pollFds.size() && _pollFds[i].fd != fd)
                --i;
        }
    }
    return 1;
}

void Server::errorfun()
{
    for (std::size_t i = 0; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd >= 0)
            close(_pollFds[i].fd);
    }
    _pollFds.clear();
    _clients.clear();
}

bool Server::isServerFd(int fd) const
{
    for (std::size_t i = 0; i < _servers.size(); ++i)
    {
        if (static_cast<int>(_servers[i].fd) == fd)
            return true;
    }
    return false;
}

void Server::acceptConnection(int serverFd)
{
    struct sockaddr_in client_addr;
    socklen_t addr_size = sizeof(client_addr);
    std::size_t server_index = 0;

    int clientFd = accept(serverFd, (struct sockaddr*)&client_addr, &addr_size);
    if (clientFd < 0)
    {
        std::cerr << "accept() failed\n";
        return;
    }
    if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == -1)
    {
        close(clientFd);
        return;
    }
    for (std::size_t i = 0; i < _servers.size(); ++i)
    {
        if (static_cast<int>(_servers[i].fd) == serverFd)
        {
            server_index = i;
            break;
        }
    }
    addFd( clientFd, POLL_IN);
    _clients.insert(std::make_pair(clientFd,Client(clientFd, _servers[server_index])));
}

void Server::addFd(int fd,short event)
{
    pollfd pfd;
    pfd.fd      = fd;
    pfd.events  = event;
    pfd.revents = 0;
    _pollFds.push_back(pfd);
}

void Server::handleCgiEvent(int fd, short rev)
{
    CgiJob* job = _cgiFds[fd];
    Client* clientPtr = getClient(job->client_fd);
    if (!clientPtr)
    {
        abortCgi(*job);
        return;
    }
    Client& client = *clientPtr;

    CgiHandler handler(client.getRequest().getRaw(), *job->loc,*job->cfg, job->path);
    handler.process(*job, fd, rev);

    if (!job->done)
        return;
    finishCgi(*job);
}

void Server::abortCgi(CgiJob& job)
{
    // The client disconnected while its CGI was still running.
    kill(job.pid, SIGKILL);
    int status = 0;
    waitpid(job.pid, &status, 0);

    removeFd(job.stdin_fd);
    removeFd(job.stdout_fd);
    _cgiFds.erase(job.stdin_fd);
    _cgiFds.erase(job.stdout_fd);

    if (fcntl(job.stdin_fd, F_GETFD) != -1)
        close(job.stdin_fd);
    if (fcntl(job.stdout_fd, F_GETFD) != -1)
        close(job.stdout_fd);

    delete &job;
}

// The client's CGI ran too long: stop it and answer 504 instead of
// silently closing the connection. Returns false if no CGI is running.
bool Server::timeoutCgi(Client& client)
{
    CgiJob* job = NULL;
    for (std::map<int, CgiJob*>::iterator it = _cgiFds.begin(); it != _cgiFds.end(); ++it)
    {
        if (it->second->client_fd == client.getFd())
        {
            job = it->second;
            break;
        }
    }
    if (!job)
        return false;
    const ServerConfig* cfg = job->cfg;
    abortCgi(*job);

    ActionResult result;
    result.status = GATEWAY_TIMEOUT;
    client.getResponse().buildFromResult(result, *cfg);
    client._state = SENDING;
    client.touch();
    setPollEvent(client.getFd(), POLLOUT);
    return true;
}

void Server::finishCgi(CgiJob& job)
{
    int status = 0;
    pid_t waited = waitpid(job.pid, &status, 0);
    while (waited < 0 && errno == EINTR)
        waited = waitpid(job.pid, &status, 0);

    Client& client = *getClient(job.client_fd);;

    ActionResult result;
    if (waited < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
    {
        result.status = BAD_GATEWAY;
        result.body = job.output;
        result.use_file = false;
    }
    else
    {
        CgiHandler handler(client.getRequest().getRaw(),*job.loc,*job.cfg,job.path);
        handler.parseCgiOutput(job.output, result);
    }
    client.getResponse().buildFromResult(result, *job.cfg);
    client._state = SENDING;
    setPollEvent(client.getFd(), POLLOUT);

    removeFd(job.stdin_fd);
    removeFd(job.stdout_fd);

    _cgiFds.erase(job.stdin_fd);
    _cgiFds.erase(job.stdout_fd);

    delete &job;
}
void Server::removeFd(int fd)
{
    for (size_t i = 0; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd == fd)
        {
            _pollFds.erase(_pollFds.begin() + i);
            return;
        }
    }
}
void Server::handleNonServerEvent(std::size_t i)
{
    int   fd  = _pollFds[i].fd;
    short rev = _pollFds[i].revents;

    if(_cgiFds.count(fd))
    {
        handleCgiEvent(fd, rev);
        return;
    }
    if (rev & POLLIN)
    {
        handleRead(fd);
    }
    if (rev & (POLLHUP | POLLERR))
    {
        removeClient(fd);
        return;
    }
    if (rev & POLLOUT)
    {
        handleWrite(fd);
    }
}

void Server::checkTimeouts()
{
    time_t now = time(NULL);
    for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end();)
    {
        if (it->second.isTimeout(now) && it->second._state != SENDING
            && timeoutCgi(it->second))
        {
            ++it;
            continue;
        }
        if (it->second.isTimeout(now))
        {
            int clientFd = it->first;
            it++;
            removeClient(clientFd);
        }
        else
            ++it;
    }
}

void Server::removeClient(int clientFd)
{
    for (std::size_t i = 0; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd == clientFd)
        {
            _pollFds.erase(_pollFds.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    _clients.erase(clientFd);
    close(clientFd);
}

void Server::handleWrite(int fd)
{
    std::map<int, Client>::iterator it = _clients.find(fd);
    if (it == _clients.end())
    {
        std::cout << "client" <<std::endl;
        return;
    }
    Client &client = it->second;
    bool done = client.writeData();
    if (!done)
        return;
    if (shouldKeepAlive(client.getRequest()))
    {
        client.reset();
        setPollEvent(fd, POLLIN);
    }
    else
        removeClient(fd);
}

bool Server::shouldKeepAlive(HttpRequest& req)
{
    std::string ver = req.getVersion();
    int con = req.get_keepAlive();


    if (ver == "HTTP/1.1")
    {
        if (con == 2)
        {
            return false;
        }
        return true;
    }
    if (ver == "HTTP/1.0")
    {
        if (con == 1)
            return true;
        return false;
    }
    return false;
}

void Server::setPollEvent(int fd, short events)
{
    for (std::size_t i = 0; i < _pollFds.size(); ++i)
    {
        if (_pollFds[i].fd == fd)
        {
            _pollFds[i].events = events;
            return;
        }
    }
}

void Server::handleRead(int fd)
{
    char    buf[4096];
    ssize_t n = recv(fd, buf, sizeof(buf), 0);
    if (n <= 0)
    {
        removeClient(fd);
        return;
    }
    std::map<int, Client>::iterator it = _clients.find(fd);
    if (it == _clients.end())
        return;

    it->second.appendData(buf, static_cast<std::size_t>(n));
    if (it->second.getState() == REQUEST_DONE)
        processRequest(fd);
}


bool Server::initContext(int fd, RequestContext& ctx)
{
    std::map<int, Client>::iterator it = _clients.find(fd);
    if (it == _clients.end())
        return false;

    ctx.client = &it->second;
    ctx.req = &ctx.client->getRequest();
    ctx.res = &ctx.client->getResponse();
    ctx.req->getRaw().connection_port = std::atoi(ctx.client->getConfig().port.c_str());
    if (ctx.req->hasError())
    {
        ActionResult r;
        r.status = ctx.req->getErrorCode();

        ctx.res->buildFromResult(r, ctx.client->getConfig());
        setPollEvent(fd, POLLOUT);
        return false;
    }

    return true;
}

bool Server::routeRequest(RequestContext& ctx)
{
    Router router(*ctx.req, _servers);
    router.resolve();

    ctx.cfg = router.getConfig();
    ctx.loc = router.getLocation();
    if (!ctx.cfg || !ctx.loc)
    {
        ActionResult r;
        r.status = 404;

        ctx.res->buildFromResult(r, ctx.client->getConfig());
        setPollEvent(ctx.client->getFd(), POLLOUT);
        return false;
    }
    if (router.isRedirect())
    {
        ActionResult r;
        r.status = router.getRedirectCode();
        r.headers["Location"] = router.getRedirectTarget();

        ctx.res->buildFromResult(r, *ctx.cfg);
        setPollEvent(ctx.client->getFd(), POLLOUT);
        return false;
    }
    return true;
}

void Server::processRequest(int fd)
{
    RequestContext ctx;

    if (!initContext(fd, ctx))
        return;  
    if (!routeRequest(ctx))
        return; 
    if (!decideRequest(ctx))
        return; 
    if(!executeAction(ctx))
        return;
    ctx.res->buildFromResult(ctx.result, *ctx.cfg);
    setPollEvent(ctx.client->getFd(), POLLOUT);
}

void Server::handleCgi(RequestContext& ctx, CgiHandler& cgi, AHandler* handler)
{
    CgiJob *job = new CgiJob();
    job->client_fd = ctx.client->getFd();
    if(!cgi.start(*job, _listenFds))
    {
        delete job;
        delete handler;

        ActionResult r;
        r.status = 500;

        ctx.res->buildFromResult(r, *ctx.cfg);
        setPollEvent(ctx.client->getFd(), POLLOUT);
        return;   
    }
    job->loc = ctx.loc;
    job->cfg = ctx.cfg;
    job->path = ctx.decision.resolved_path;
    _cgiFds[job->stdin_fd] = job;
    _cgiFds[job->stdout_fd] = job;
    addFd(job->stdin_fd, POLLOUT);
    addFd(job->stdout_fd, POLLIN);
    ctx.client->_state = REQUEST_DONE;

    delete handler;
}
bool Server::executeAction(RequestContext& ctx)
{
    AHandler* handler = createHandler(ctx.decision.action_type,
    ctx.req->getRaw(), *ctx.loc,*ctx.cfg,ctx.decision.resolved_path);

    if (!handler)
    {
        ActionResult r;
        r.status = 500;

        ctx.res->buildFromResult(r, *ctx.cfg);
        setPollEvent(ctx.client->getFd(), POLLOUT);
        return false;
    }
    CgiHandler* cgi = dynamic_cast<CgiHandler*>(handler);
    if (cgi)
    {
        handleCgi(ctx, *cgi, handler);
        return false;
    }
    ctx.result = handler->handle();
    delete handler;
    
    return true;
}

bool Server::decideRequest(RequestContext& ctx)
{
    const Request& raw = ctx.req->getRaw();

    ctx.decision = Decision::decide(raw,*ctx.cfg,*ctx.loc,ctx.req->getUri());
    if(ctx.decision.action_type == ACTION_ERROR)
    {
        ActionResult r;
        r.status = ctx.decision.status_code;

        ctx.res->buildFromResult(r, *ctx.cfg);
        setPollEvent(ctx.client->getFd(), POLLOUT);
        return false;
    }
    return true;
}

Client* Server::getClient(int fd)
{
    std::map<int, Client>::iterator it = _clients.find(fd);
    if (it == _clients.end())
        return NULL;
    return &it->second;
}

AHandler* Server::createHandler(ActionType actionType,const Request& raw,const LocationConfig& loc,const ServerConfig&   cfg,const std::string&    resolved_path)
{
    switch (actionType)
    {
        case ACTION_STATIC_FILE:
            return new StaticFileHandler(raw, loc, cfg, resolved_path);
        case ACTION_DIRECTORY:
            return new DirectoryHandler(raw, loc, cfg, resolved_path);
        case ACTION_CGI:
            return new CgiHandler(raw, loc, cfg, resolved_path);
        case ACTION_UPLOAD:
            return new UploadHandler(raw, loc, cfg, resolved_path);
        case ACTION_DELETE:
            return new DeleteHandler(raw, loc, cfg, resolved_path);
        default:
            return NULL;
    }
}
