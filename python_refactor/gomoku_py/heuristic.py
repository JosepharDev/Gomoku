from __future__ import annotations

from .board import Board, Cell, opponent
from .rules import DIRS


class Heuristic:
    @staticmethod
    def evaluate(board: Board, player: Cell) -> int:
        return Heuristic.score_for_player(board, player) - Heuristic.score_for_player(board, opponent(player))

    @staticmethod
    def score_for_player(board: Board, player: Cell) -> int:
        total = board.get_captures(player) * 500

        for row in range(Board.SIZE):
            for col in range(Board.SIZE):
                if board.get(row, col) != player:
                    continue

                for dr, dc in DIRS:
                    pr, pc = row - dr, col - dc
                    if board.in_bounds(pr, pc) and board.get(pr, pc) == player:
                        continue
                    total += Heuristic.score_line(board, row, col, dr, dc, player)

        return total

    @staticmethod
    def score_line(board: Board, row: int, col: int, dr: int, dc: int, player: Cell) -> int:
        count = 0
        r, c = row, col

        while board.in_bounds(r, c) and board.get(r, c) == player:
            count += 1
            r += dr
            c += dc

        if count == 0:
            return 0

        back_r, back_c = row - dr, col - dc
        open_back = board.in_bounds(back_r, back_c) and board.is_empty(back_r, back_c)
        open_front = board.in_bounds(r, c) and board.is_empty(r, c)
        opens = int(open_back) + int(open_front)

        if count >= 5:
            return 1_000_000
        if count == 4:
            return 100_000 if opens == 2 else 10_000 if opens == 1 else 0
        if count == 3:
            return 5_000 if opens == 2 else 1_000 if opens == 1 else 0
        if count == 2:
            return 100 if opens == 2 else 10 if opens == 1 else 0
        if count == 1:
            return 5 if opens == 2 else 0
        return 0
