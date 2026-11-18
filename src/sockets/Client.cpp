#include "Client.hpp"

Client::Client(int fd, ServerConfig& config): _fd(fd), _config(config)
{
    _lastActive = time(NULL);
    _state = READING_REQUEST;
}

Client::Client(const Client& other): _config(other._config)
{   
    _fd = other._fd;
    _readBuf = other._readBuf;
    _request = other._request;
    _response = other._response;
    _lastActive = other._lastActive;
    _state = other._state;
}

Client& Client::operator=(const Client& other)
{
    if (this != &other)
    {
        _fd = other._fd;
        _readBuf = other._readBuf;
        _config = other._config;
        _request = other._request;
        _response = other._response;
        _lastActive = other._lastActive;
        _state = other._state;
    }
    return *this;
}

Client::~Client() 
{

}

void Client::appendData(const char* data, std::size_t len)
{
    _request.feed(data, len);
    _lastActive = time(NULL);
    if (_request.isComplete() || _request.hasError())
        _state = REQUEST_DONE;
}

int Client::getFd() const
{
    return _fd;
}

bool Client::isTimeout(time_t now) const
{
    return difftime(now, _lastActive) > 30;
}

void Client::touch()
{
    _lastActive = time(NULL);
}

void Client::reset()
{
    _readBuf.clear();
    _request = HttpRequest();
    _response = HttpResponse();
    _lastActive = time(NULL);
    _state = READING_REQUEST;
}

bool Client::writeData()
{
    std::string chunk;
    ssize_t sent;

    chunk = _response.nextChunk(4096);
    if (chunk.empty())
    {
        _state = DONE;
        return _response.isDone();
    }
    sent = send(_fd, chunk.c_str(), chunk.size(), 0);
    if (sent <= 0)
    {
        _response.rewindBytes(chunk.size());
        return false;
    }
    _lastActive = time(NULL);
    if (sent < static_cast<ssize_t>(chunk.size()))
        _response.rewindBytes(chunk.size() - sent);
    if (_response.isDone())
        _state = DONE;
    return _response.isDone();
}

int Client::getState() const 
{
    return _state;
}

HttpRequest& Client::getRequest()
{
    return _request;
}

ServerConfig& Client::getConfig()
{
    return _config;
}

HttpResponse& Client::getResponse()
{
    return _response;
}