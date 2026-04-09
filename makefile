NAME     = Gomoku

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -I/usr/local/include
LIBS     = -L/usr/local/lib -lsfml-graphics -lsfml-window -lsfml-system

SRCS     = main.cpp
OBJS     = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re