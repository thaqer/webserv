#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <ctime>
#include "http_request.hpp"
#include "http_response.hpp"
#include "config.hpp"
#include <sys/socket.h>
#include <cerrno>

enum ClientState {
    READING_REQUEST,
    REQUEST_DONE,
    SENDING,
    DONE
};

class Client {
    private:
        int _fd;
        std::string _readBuf;
        HttpRequest _request;
        time_t _lastActive;
        ServerConfig& _config;
    public:
        HttpResponse _response;
        ClientState _state;
        Client(int fd, ServerConfig& config);
        Client(const Client& other);
        Client& operator=(const Client& other);
        ~Client();

        void appendData(const char* data, std::size_t len);
        bool writeData();
        bool isTimeout(time_t now) const;
        void touch();
        void reset();
        int getFd() const;
        int getState() const;
        ServerConfig& getConfig();
        HttpRequest& getRequest();
        HttpResponse& getResponse();
};
#endif
