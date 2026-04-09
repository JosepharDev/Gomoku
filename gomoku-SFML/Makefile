NAME        = Gomoku

CXX         = c++
# CXXFLAGS    = -Wall -Wextra -Werror -std=c++17
LDFLAGS     = -lsfml-graphics -lsfml-window -lsfml-system

SRCS        = main.cpp
OBJS        = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME) $(LDFLAGS)

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
