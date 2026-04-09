# Gomoku Python Refactor

This directory is a Python refactor of the C++ engine in `Gomoku/test`.

## Structure

- `gomoku_py/board.py`: board state, captures, candidate-move generation
- `gomoku_py/rules.py`: legal moves, captures, win checks, free-three logic
- `gomoku_py/heuristic.py`: board evaluation scoring
- `gomoku_py/ai.py`: minimax + alpha-beta AI
- `gomoku_py/game.py`: CLI game loop (1v1 and vs AI)
- `gomoku_py/pygame_gui.py`: pygame graphical UI (1v1 and vs AI)
- `main.py`: runner
- `run_pygame.py`: pygame runner
- `tests/test_engine.py`: basic engine tests

## Run

```bash
cd /home/josephardev/Desktop/Gomoku/python_refactor
python3 -m pip install -r requirements.txt
python3 main.py
```

## Run GUI (pygame)

```bash
cd /home/josephardev/Desktop/Gomoku/python_refactor
python3 -m pip install -r requirements.txt
python3 run_pygame.py
```

## Controls

- `row col`: place stone (example: `9 9`)
- `m`: toggle mode (`1v1` / `vs AI`) and restart
- `r`: restart current mode
- `q`: quit

## GUI Controls

- Left click: place stone
- `m`: toggle mode (`1v1` / `vs AI`) and restart
- `r`: restart current mode
- `q`: quit window

## Test

```bash
cd /home/josephardev/Desktop/Gomoku/python_refactor
python3 -m unittest discover -s tests -p 'test_*.py' -v
```
