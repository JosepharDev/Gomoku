NAME     = Gomoku

CXX      = c++
CXXFLAGS = -std=c++17 -O2 -Wall -I/home/yoyahya/Desktop/Gomoku/sfml/include
LIBS     = -L/home/yoyahya/Desktop/Gomoku/sfml/lib -lsfml-graphics -lsfml-window -lsfml-system

SRCS     = main.cpp Board.cpp Game.cpp GameRender.cpp Button.cpp AI.cpp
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

# export LD_LIBRARY_PATH=/home/yoyahya/Desktop/Gomoku/sfml/lib:$LD_LIBRARY_PATH
# ./Gomoku