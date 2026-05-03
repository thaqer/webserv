NAME    = webserv
CXX      = c++
CXXFLAGS  = -Wall -Werror -Wextra -std=c++98 -I include

objDir  = obj
GREEN   = \033[0;32m
RED     = \033[0;31m
RESET   = \033[0m
ARROW   = ✔

SRCS    = src/main.cpp \
          src/decision.cpp \
          src/Router.cpp \
          src/http_parser.cpp \
          src/http_parser_request.cpp \
          src/http_parser_headers.cpp \
          src/http_parser_body.cpp \
          src/http_parser_utils.cpp \
          src/http_request.cpp \
          src/http_response.cpp \
          src/http_response_utils.cpp \
          src/config/config.cpp \
          src/config/ConfigParser.cpp \
          src/config/LocationConfig.cpp \
          src/config/ServerConfig.cpp \
          src/sockets/Client.cpp \
          src/sockets/Server.cpp \
          src/sockets/SocketManager.cpp \
          src/handlers/static_file.cpp \
          src/handlers/directory.cpp \
          src/handlers/delete.cpp \
          src/handlers/upload.cpp \
          src/handlers/cgi.cpp \
            

OBJS    = $(SRCS:%.cpp=$(objDir)/%.o)

all: $(NAME)

$(NAME): $(OBJS)
	@echo "$(GREEN)Making $(NAME)...$(RESET)"
	@$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJS)
	@echo "$(GREEN)Done $(ARROW)$(RESET)"

$(objDir)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	@echo "$(RED)Deleting $(objDir)...$(RESET)"
	@rm -rf $(objDir)
	@echo "$(RED)Done $(ARROW)$(RESET)"

fclean: clean
	@echo "$(RED)Deleting $(NAME)...$(RESET)"
	@rm -f $(NAME)
	@echo "$(RED)Done $(ARROW)$(RESET)"

re: fclean all

.PHONY: all clean fclean re
