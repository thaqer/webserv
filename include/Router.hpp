#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "config.hpp"
#include "http_request.hpp"
class Router {
    private:
        HttpRequest&               _request;
        std::vector<ServerConfig>& _configs;
        const ServerConfig*        _matchedConfig;
        const LocationConfig*      _matchedLocation;

        const ServerConfig*  matchServer(int port, const std::string& host_name) const;
        static std::string   stripPortFromHost(const std::string& host_header);

    public:
        Router(HttpRequest& req, std::vector<ServerConfig>& configs);
        void                  resolve();
        const ServerConfig*   getConfig()          const;
        const LocationConfig* getLocation()         const;
        bool                  isRedirect()          const;
        std::string           getRedirectTarget()   const;
        int                   getRedirectCode()     const;
};

#endif
