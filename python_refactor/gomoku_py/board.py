from __future__ import annotations

from dataclasses import dataclass
from typing import List

Cell = int
EMPTY: Cell = 0
BLACK: Cell = 1
WHITE: Cell = -1


def opponent(player: Cell) -> Cell:
    return WHITE if player == BLACK else BLACK


@dataclass(frozen=True)
class Move:
    row: int
    col: int


class Board:
    SIZE = 19

    def __init__(self) -> None:
        self.cells: List[Cell] = [EMPTY] * (self.SIZE * self.SIZE)
        self.black_captures = 0
        self.white_captures = 0

    def idx(self, row: int, col: int) -> int:
        return row * self.SIZE + col

    def in_bounds(self, row: int, col: int) -> bool:
        return 0 <= row < self.SIZE and 0 <= col < self.SIZE

    def get(self, row: int, col: int) -> Cell:
        return self.cells[self.idx(row, col)]

    def set(self, row: int, col: int, value: Cell) -> None:
        self.cells[self.idx(row, col)] = value

    def is_empty(self, row: int, col: int) -> bool:
        return self.get(row, col) == EMPTY

    def add_captures(self, player: Cell, count: int) -> None:
        if player == BLACK:
            self.black_captures += count
        else:
            self.white_captures += count

    def get_captures(self, player: Cell) -> int:
        return self.black_captures if player == BLACK else self.white_captures

    def clone(self) -> "Board":
        cloned = Board()
        cloned.cells = self.cells.copy()
        cloned.black_captures = self.black_captures
        cloned.white_captures = self.white_captures
        return cloned

    def get_candidate_moves(self, current_player: Cell) -> List[Move]:
        del current_player
        seen = [False] * (self.SIZE * self.SIZE)
        moves: List[Move] = []
        any_stone = False

        for row in range(self.SIZE):
            for col in range(self.SIZE):
                if self.get(row, col) == EMPTY:
                    continue
                any_stone = True
                for dr in range(-2, 3):
                    for dc in range(-2, 3):
                        nr = row + dr
                        nc = col + dc
                        if not self.in_bounds(nr, nc):
                            continue
                        if not self.is_empty(nr, nc):
                            continue
                        index = self.idx(nr, nc)
                        if seen[index]:
                            continue
                        seen[index] = True
                        moves.append(Move(nr, nc))

        if not any_stone:
            moves.append(Move(self.SIZE // 2, self.SIZE // 2))

        return moves
