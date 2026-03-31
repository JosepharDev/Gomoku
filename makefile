NAME     = Gomoku

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic

SFML_SRC = /home/yoyahya/goinfre/SFML-2.6.1
SFML_BUILD = $(SFML_SRC)/build

INCLUDES = -I$(SFML_SRC)/include
LIBS = -L$(SFML_BUILD)/lib -lsfml-graphics -lsfml-window -lsfml-system

SRCS     = main.cpp
OBJS     = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re


# LD_LIBRARY_PATH=/home/yoyahya/goinfre/SFML-2.6.1/build/lib ./Gomoku