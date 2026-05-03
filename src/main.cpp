#include "config.hpp"
#include "Server.hpp"
#include <csignal>
#include <iostream>
#include <signal.h>

volatile sig_atomic_t server_running = 1;
void handle_sigint(int sig)
{
    (void)sig;
    server_running= 0;
}

int main(int argc, char** argv)
{
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, handle_sigint);
    std::string config_path = "config/web.conf";  
    if (argc == 2)
        config_path = argv[1];
    else if (argc != 1)
    {
        std::cerr << "Usage: " << argv[0] << " [configuration_file]\n";
        return 1;
    }

    try
    {
        ConfigParser config(config_path);
        if (config._servers.empty())
        {
            std::cerr << "webserv: no server blocks found in " << config_path << "\n";
            return 1;
        }

        Server server(config);
        server.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "webserv: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
