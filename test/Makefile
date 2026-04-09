NAME    = Gomoku
CXX      = c++ 
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -g3

SANITIZE ?= 0
ifeq ($(SANITIZE),1)
CXXFLAGS += -fsanitize=address
LDFLAGS  += -fsanitize=address
endif


# Prefer distro SFML shared libs.
CXXFLAGS += -I$(CURDIR) -I/usr/include
LDFLAGS  += -L/usr/lib/x86_64-linux-gnu
LDLIBS   += -lsfml-graphics -lsfml-window -lsfml-system

SRCS = main.cpp Board.cpp Rules.cpp \
       AI.cpp Heuristic.cpp GUI.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(NAME)

asan:
	$(MAKE) SANITIZE=1 re


$(NAME): $(OBJS)
	$(CXX)  $(CXXFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all asan clean fclean re