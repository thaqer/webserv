#include "SocketManager.hpp"

SocketManager::SocketManager(std::vector<ServerConfig>& configs)
    : _config(configs)
{
    bindAll();
}

SocketManager::SocketManager(const SocketManager& other)
    : _listenFds(other._listenFds),
      _config(other._config)
{
}

SocketManager& SocketManager::operator=(const SocketManager& other)
{
    if (this != &other)
    {
        _listenFds = other._listenFds;
        _config = other._config;
    }
    return *this;
}

SocketManager::~SocketManager()
{
    for (size_t i = 0; i < _listenFds.size(); ++i)
        close(_listenFds[i]);
}

void SocketManager::bindAll()
{
    for (size_t i = 0; i < _config.size(); ++i)
    {
        int fd = createSocket(_config[i].host, _config[i].port);
        std::cout << "Server " << i + 1 << " host:" << _config[i].host <<", port: " << _config[i].port <<std::endl;
        _listenFds.push_back(fd);
        _config[i].fd = static_cast<std::size_t>(fd);
    }
}

const char* SocketManager::CreateSocketException::what() const throw()
{
    return "SocketManager: failed to create/bind/listen socket";;
}


struct addrinfo* SocketManager::resolveAddress(const std::string& host, const std::string& port)
{
    struct addrinfo hints;
    struct addrinfo* res = NULL;

    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (host.empty())
        hints.ai_flags = AI_PASSIVE;
    if (getaddrinfo(host.empty() ? NULL : host.c_str(),
                    port.c_str(), &hints, &res) != 0)
        throw CreateSocketException();
    return res;
}

int SocketManager::createAndBind(struct addrinfo* res)
{
    int fd = -1;
    int opt = 1;

    for (struct addrinfo* p = res; p != NULL; p = p->ai_next)
    {
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0)
        {
            perror("socket");
            continue;
        }
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
            perror("setsockopt");
        if (bind(fd, p->ai_addr, p->ai_addrlen) == 0)
            return fd;
        perror("bind");
        close(fd);
        fd = -1;
    }
    return -1;
}

int SocketManager::setupSocket(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (listen(fd, SOMAXCONN) < 0)
    {
        perror("listen");
        return 0;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0)
    {
        perror("fcntl");
        return 0;
    }
    return 1;
}

int SocketManager::createSocket(const std::string& host, const std::string& port)
{
    struct addrinfo* res = resolveAddress(host, port);

    int fd = createAndBind(res);

    if (fd < 0 || setupSocket(fd) == 0)
    {
        if (fd > 0)
            close(fd);

        freeaddrinfo(res);
        throw CreateSocketException();
    }
    freeaddrinfo(res);
    return fd;
}

std::vector<int>& SocketManager::getFds()
{
    return _listenFds;
}

