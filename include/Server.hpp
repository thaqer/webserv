#ifndef SERVER_HPP
#define SERVER_HPP

#include <vector>
#include <map>
#include <poll.h>
#include <cerrno>
#include <ctime>
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <csignal>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "Client.hpp"
#include "config.hpp"
#include "SocketManager.hpp"
#include "handler.hpp"
#include "decision.hpp"
#include "Router.hpp"
#include "CgiJob.hpp"
extern volatile sig_atomic_t server_running;

struct RequestContext
{
    Client*         client;
    HttpRequest*    req;
    HttpResponse*   res;
    const ServerConfig*   cfg;
    const LocationConfig* loc;
    Decision decision;
    ActionResult           result;
};

class Server {
private:
    std::vector<pollfd>       _pollFds;
    std::map<int, Client>     _clients;
    std::vector<ServerConfig> _servers;
    SocketManager             socketManager;
    std::map<int, CgiJob*> _cgiFds;
    std::vector<int>        _listenFds; 
   
    void acceptConnection(int serverFd);
    void removeClient(int fd);
    void checkTimeouts();
    void errorfun();
    void removeFd(int fd);

    bool isServerFd(int fd) const;
    void setPollEvent(int fd, short events);
    int  checkEvents(int ret);
    void handleNonServerEvent(std::size_t i);  
   
    void      processRequest(int fd);
    AHandler* createHandler(ActionType actionType,
                             const Request& raw,
                             const LocationConfig& loc,
                             const ServerConfig& cfg,
                             const std::string& resolved_path);
    bool shouldKeepAlive(HttpRequest& req);
    bool decideRequest(RequestContext& ctx);

    void handleRead(int fd);
    void handleWrite(int fd);
    bool initContext(int fd, RequestContext& ctx);
    bool routeRequest(RequestContext& ctx);
    void handleCgi(RequestContext& ctx, CgiHandler& cgi,AHandler* handler);
    Client* getClient(int fd);
    bool executeAction(RequestContext& ctx);
    void addFd(int fd,short event);
    void handleCgiEvent(int fd, short rev);
    void finishCgi(CgiJob& job);
    void abortCgi(CgiJob& job);
    bool timeoutCgi(Client& client);
public:
    Server();
    Server(const ConfigParser& config);
    Server(const Server& other);
    Server& operator=(const Server& other);
    ~Server();

    void run();
};

#endif
