NAME = webServ

SRC =  ./Request/HttpParser.cpp ./Request/HttpRequest.cpp ./Response/HttpResponse.cpp ./server/server.cpp ./server/handle_client.cpp ./server/handle_read.cpp ./server/handle_write.cpp ./handlerRequest/RequestHandler.cpp \
		./Config/CgiHandler.cpp ./Config/ConfigParser.cpp ./Config/router.cpp ./httpExecption/HttpExecption.cpp  ./Session_cookies/SessionManager.cpp

HEADRS = ./Config/CgiHandler.hpp ./Config/ConfigParser.hpp ./Config/LocationConfig.hpp ./Config/router.hpp ./Config/ServerConfig.hpp ./server/server.hpp\
			./Request/HttpParser.hpp  ./Request/HttpRequest.hpp ./Response/HttpResponse.hpp ./handlerRequest/RequestHandler.hpp ./httpExecption/HttpException.hpp ./Session_cookies/Session.hpp ./Session_cookies/SessionManager.hpp

OBJC = ${SRC:.cpp=.o}
CXXFLAGE = -Wall -Wextra -Werror -std=c++98
CXX = c++
RM = rm -rf 

all: ${NAME}

%.o: %.cpp ${HEADRS}
	${CXX} ${CXXFLAGE} -c $< -o $@

${NAME}: ${OBJC}
	${CXX} ${CXXFLAGE} ${OBJC} -o ${NAME} 

clean: 
	${RM} ${OBJC}

fclean: clean 
	${RM} ${NAME}

re: fclean all