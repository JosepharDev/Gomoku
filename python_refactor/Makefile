NAME := Gomoku
PYTHON := /home/josephardev/Desktop/.venv/bin/python

all: $(NAME)

$(NAME):
	@echo "$(NAME) wrapper ready"

run:
	$(PYTHON) main.py

gui:
	$(PYTHON) run_pygame.py

test:
	$(PYTHON) -m unittest discover -s tests -p 'test_*.py' -v

clean:
	find . -type d -name '__pycache__' -prune -exec rm -rf {} +
	find . -type f -name '*.pyc' -delete

fclean: clean
	rm -f .coverage

re: fclean all

.PHONY: all run gui test clean fclean re
