#include "Router.hpp"
#include <cstdlib>

// no need for it anymore — this was the full reference implementation written
// correct version below (daniah)

// Router::Router(HttpRequest& req, std::vector<ServerConfig>& configs)
//     : _request(req), _configs(configs),
//       _matchedConfig(NULL), _matchedLocation(NULL)
// {
// }

// // Host header can be "example.com:8080" — strip the port part
// std::string Router::stripPortFromHost(const std::string& host_header)
// {
//     std::string::size_type colon = host_header.find(':');
//     if (colon != std::string::npos)
//         return (host_header.substr(0, colon));
//     return (host_header);
// }

// // Match by port first, then refine by Host header.
// // Returns the best matching ServerConfig, or NULL if no port match at all.
// const ServerConfig* Router::matchServer(int port, const std::string& host_name) const
// {
//     const ServerConfig* fallback = NULL;

//     for (std::size_t i = 0; i < _configs.size(); ++i)
//     {
//         if (std::atoi(_configs[i].port.c_str()) != port)
//             continue;

//         // keep the first port match as a fallback (nginx default server behaviour)
//         if (!fallback)
//             fallback = &_configs[i];

//         // exact host name match wins immediately
//         if (!host_name.empty() && _configs[i].host == host_name)
//             return (&_configs[i]);
//     }
//     return fallback;
// }

// void Router::resolve()
// {
//     int         port        = _request.getRaw().connection_port;
//     std::string host_header = _request.getHeader("Host");
//     std::string host_name   = stripPortFromHost(host_header);

//     _matchedConfig = matchServer(port, host_name);
//     if (!_matchedConfig)
//         return;

//     _matchedLocation = ConfigMatcher::matchLocation(
//         _matchedConfig->locations,
//         _request.getUri()
//     );
// }

// const ServerConfig* Router::getConfig() const
// {
//     return _matchedConfig;
// }

// const LocationConfig* Router::getLocation() const
// {
//     return _matchedLocation;
// }

// bool Router::isRedirect() const
// {
//     return (_matchedLocation && _matchedLocation->has_redirect);
// }

// std::string Router::getRedirectTarget() const
// {
//     if (!_matchedLocation)
//         return "";
//     return _matchedLocation->redirect_to;
// }

// int Router::getRedirectCode() const
// {
//     if (!_matchedLocation)
//         return 301;
//     if (_matchedLocation->redirect_code > 0)
//         return _matchedLocation->redirect_code;
//     return 301;
// }

// ── new code(daniah) ──────────────────────────────

Router::Router(HttpRequest& req, std::vector<ServerConfig>& configs)
    : _request(req), _configs(configs),
      _matchedConfig(NULL), _matchedLocation(NULL)
{
}

// strips the port from the Host header — "example.com:8080" becomes "example.com"
std::string Router::stripPortFromHost(const std::string& host_header)
{
    std::string::size_type colon = host_header.find(':');
    if (colon != std::string::npos)
        return host_header.substr(0, colon);
    return host_header;
}

// loops all server configs, returns the one that matches both port and Host header
// falls back to the first port match if no host name match found (nginx default server behaviour)
const ServerConfig* Router::matchServer(int port, const std::string& host_name) const
{
    const ServerConfig* fallback = NULL;

    for (std::size_t i = 0; i < _configs.size(); ++i)
    {
        if (std::atoi(_configs[i].port.c_str()) != port)
            continue;
        if (!fallback)
            fallback = &_configs[i];
        if (!host_name.empty() && _configs[i].host == host_name)
            return &_configs[i];
    }
    return fallback;
}

// finds the right server config by port + Host header, then finds the right location by URI
void Router::resolve()
{
    int         port        = _request.getRaw().connection_port;
    std::string host_name   = stripPortFromHost(_request.getHeader("Host"));

    _matchedConfig = matchServer(port, host_name);
    if (!_matchedConfig)
        return;

    _matchedLocation = ConfigMatcher::matchLocation(
        _matchedConfig->locations,
        _request.getUri()
    );
}

const ServerConfig* Router::getConfig() const
{
    return _matchedConfig;
}

const LocationConfig* Router::getLocation() const
{
    return _matchedLocation;
}

bool Router::isRedirect() const
{
    return (_matchedLocation && _matchedLocation->has_redirect);
}

std::string Router::getRedirectTarget() const
{
    if (!_matchedLocation)
        return "";
    return _matchedLocation->redirect_to;
}

int Router::getRedirectCode() const
{
    if (!_matchedLocation)
        return 301;
    if (_matchedLocation->redirect_code > 0)
        return _matchedLocation->redirect_code;
    return 301;
}
