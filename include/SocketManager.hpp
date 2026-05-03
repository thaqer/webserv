#ifndef SOCKET_MANAGER_HPP
#define SOCKET_MANAGER_HPP

#include <vector>
#include <stdexcept>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netdb.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <cstdio>
#include "config.hpp"
class SocketManager {
    public:
        SocketManager(std::vector<ServerConfig>& configs);
        SocketManager(const SocketManager& other);
        SocketManager& operator=(const SocketManager& other);
        ~SocketManager();

        std::vector<int>& getFds();

        class CreateSocketException : public std::exception {
        public:
            const char* what() const throw();
        };

    private:
        std::vector<int>          _listenFds;
        std::vector<ServerConfig>& _config;

        void    bindAll();
        int     setupSocket(int fd);
        int     createSocket(const std::string& host, const std::string& port);
        struct addrinfo* resolveAddress(const std::string& host, const std::string& port);
        int createAndBind(struct addrinfo* res);
};

#endif
