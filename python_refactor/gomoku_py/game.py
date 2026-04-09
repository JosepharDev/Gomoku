from __future__ import annotations

from typing import Optional

from .ai import AI
from .board import BLACK, EMPTY, WHITE, Board, Cell, opponent
from .rules import Rules


def cell_to_char(cell: Cell) -> str:
    if cell == BLACK:
        return "X"
    if cell == WHITE:
        return "O"
    return "."


def player_name(player: Cell) -> str:
    return "Black (X)" if player == BLACK else "White (O)"


class GomokuCLI:
    def __init__(self, ai_depth: int = 2) -> None:
        self.board = Board()
        self.current_player: Cell = BLACK
        self.game_over = False
        self.winner: Cell = EMPTY
        self.vs_ai = False
        self.ai = AI(depth=ai_depth)

    def reset(self) -> None:
        self.board = Board()
        self.current_player = BLACK
        self.game_over = False
        self.winner = EMPTY

    def render(self) -> None:
        print("\n   " + " ".join(f"{c:2d}" for c in range(Board.SIZE)))
        for row in range(Board.SIZE):
            line = " ".join(f" {cell_to_char(self.board.get(row, col))}" for col in range(Board.SIZE))
            print(f"{row:2d} {line}")

        print(f"\nCaptures - Black: {self.board.get_captures(BLACK)} | White: {self.board.get_captures(WHITE)}")
        mode = "vs AI" if self.vs_ai else "1v1"
        print(f"Mode: {mode}")

        if self.game_over:
            if self.winner == EMPTY:
                print("Game over: Draw.")
            else:
                print(f"Game over: {player_name(self.winner)} wins!")
            print("Type 'r' to restart, 'm' to toggle mode, or 'q' to quit.")
        else:
            print(f"Turn: {player_name(self.current_player)}")
            print("Enter move as: row col   (or 'm' toggle mode, 'r' restart, 'q' quit)")

    def check_terminal(self) -> None:
        if Rules.is_win(self.board, BLACK):
            self.game_over = True
            self.winner = BLACK
        elif Rules.is_win(self.board, WHITE):
            self.game_over = True
            self.winner = WHITE
        elif not self.board.get_candidate_moves(self.current_player):
            self.game_over = True
            self.winner = EMPTY

    def play_move(self, row: int, col: int) -> bool:
        if not Rules.is_legal_move(self.board, row, col, self.current_player):
            return False
        Rules.apply_move(self.board, row, col, self.current_player)
        self.check_terminal()
        if not self.game_over:
            self.current_player = opponent(self.current_player)
        return True

    def maybe_ai_turn(self) -> None:
        if self.game_over or not self.vs_ai or self.current_player != WHITE:
            return
        move = self.ai.find_best_move(self.board, WHITE)
        if move.row == -1:
            self.game_over = True
            self.winner = EMPTY
            return
        Rules.apply_move(self.board, move.row, move.col, WHITE)
        self.check_terminal()
        if not self.game_over:
            self.current_player = BLACK

    def handle_command(self, text: str) -> Optional[bool]:
        cmd = text.strip().lower()
        if cmd == "q":
            return False
        if cmd == "r":
            self.reset()
            return True
        if cmd == "m":
            self.vs_ai = not self.vs_ai
            self.reset()
            print(f"Switched mode to {'vs AI' if self.vs_ai else '1v1'}.")
            return True
        return None

    def run(self) -> None:
        print("Gomoku Python Refactor")
        print("Default mode: 1v1. Toggle with 'm'.")

        while True:
            self.maybe_ai_turn()
            self.render()

            user_input = input("> ").strip()
            cmd_result = self.handle_command(user_input)
            if cmd_result is False:
                print("Bye!")
                break
            if cmd_result is True:
                continue

            if self.game_over:
                print("Game is over. Use 'r', 'm', or 'q'.")
                continue

            parts = user_input.split()
            if len(parts) != 2:
                print("Invalid input. Use: row col")
                continue

            try:
                row, col = int(parts[0]), int(parts[1])
            except ValueError:
                print("Row/col must be integers.")
                continue

            if not self.play_move(row, col):
                print("Illegal move. Try another position.")
                continue
