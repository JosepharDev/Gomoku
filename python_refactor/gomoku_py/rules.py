from __future__ import annotations

from dataclasses import dataclass
from typing import Set, Tuple

from .board import BLACK, EMPTY, WHITE, Board, Cell, opponent

DIRS = (
    (0, 1),
    (1, 0),
    (1, 1),
    (1, -1),
)


@dataclass(frozen=True)
class MoveRecord:
    row: int
    col: int
    player: Cell
    captured: tuple[tuple[int, int], ...]
    captured_pairs: int


class Rules:
    FREE_THREE_PATTERNS = ("_XXX_", "_XX_X_", "_X_XX_")

    @staticmethod
    def _line_signature(board: Board, row: int, col: int, player: Cell, dr: int, dc: int, radius: int = 4) -> tuple[str, int]:
        chars: list[str] = []
        center = radius
        for step in range(-radius, radius + 1):
            rr = row + step * dr
            cc = col + step * dc
            if not board.in_bounds(rr, cc):
                chars.append("#")
                continue

            cell = board.get(rr, cc)
            if cell == EMPTY:
                chars.append("_")
            elif cell == player:
                chars.append("X")
            else:
                chars.append("O")

        return "".join(chars), center

    @staticmethod
    def apply_move_record(board: Board, row: int, col: int, player: Cell) -> MoveRecord:
        board.set(row, col, player)
        captured = Rules._capture_coords(board, row, col, player)
        for cr, cc in captured:
            board.set(cr, cc, EMPTY)
        captured_pairs = len(captured) // 2
        board.add_captures(player, captured_pairs)
        return MoveRecord(
            row=row,
            col=col,
            player=player,
            captured=tuple(captured),
            captured_pairs=captured_pairs,
        )

    @staticmethod
    def undo_move(board: Board, record: MoveRecord) -> None:
        board.set(record.row, record.col, EMPTY)
        restored = opponent(record.player)
        for cr, cc in record.captured:
            board.set(cr, cc, restored)
        board.add_captures(record.player, -record.captured_pairs)

    @staticmethod
    def apply_move(board: Board, row: int, col: int, player: Cell) -> int:
        record = Rules.apply_move_record(board, row, col, player)
        return record.captured_pairs

    @staticmethod
    def perform_captures(board: Board, row: int, col: int, player: Cell) -> int:
        captured = Rules._capture_coords(board, row, col, player)
        for cr, cc in captured:
            board.set(cr, cc, EMPTY)
        return len(captured) // 2

    @staticmethod
    def _capture_coords(board: Board, row: int, col: int, player: Cell) -> Set[Tuple[int, int]]:
        opp = opponent(player)
        captured: Set[Tuple[int, int]] = set()

        for dr, dc in DIRS:
            r1, c1 = row + dr, col + dc
            r2, c2 = row + 2 * dr, col + 2 * dc
            r3, c3 = row + 3 * dr, col + 3 * dc

            if (
                board.in_bounds(r3, c3)
                and board.get(r1, c1) == opp
                and board.get(r2, c2) == opp
                and board.get(r3, c3) == player
            ):
                captured.add((r1, c1))
                captured.add((r2, c2))

            rb1, cb1 = row - dr, col - dc
            rb2, cb2 = row - 2 * dr, col - 2 * dc
            rb3, cb3 = row - 3 * dr, col - 3 * dc

            if (
                board.in_bounds(rb3, cb3)
                and board.get(rb1, cb1) == opp
                and board.get(rb2, cb2) == opp
                and board.get(rb3, cb3) == player
            ):
                captured.add((rb1, cb1))
                captured.add((rb2, cb2))

        return captured

    @staticmethod
    def captures_from_move(board: Board, row: int, col: int, player: Cell) -> int:
        if not board.in_bounds(row, col) or not board.is_empty(row, col):
            return 0
        board.set(row, col, player)
        captured = len(Rules._capture_coords(board, row, col, player)) // 2
        board.set(row, col, EMPTY)
        return captured

    @staticmethod
    def _captured_line_stones_from_move(board: Board, row: int, col: int, player: Cell) -> Set[Tuple[int, int]]:
        if not board.in_bounds(row, col) or not board.is_empty(row, col):
            return set()
        board.set(row, col, player)
        captured = Rules._capture_coords(board, row, col, player)
        board.set(row, col, EMPTY)
        return captured

    @staticmethod
    def count_in_dir(board: Board, row: int, col: int, player: Cell, dr: int, dc: int) -> int:
        count = 0
        r, c = row + dr, col + dc
        while board.in_bounds(r, c) and board.get(r, c) == player:
            count += 1
            r += dr
            c += dc
        return count

    @staticmethod
    def check_win_by_alignment(board: Board, player: Cell) -> bool:
        winning_lines: list[Set[Tuple[int, int]]] = []

        for row in range(Board.SIZE):
            for col in range(Board.SIZE):
                if board.get(row, col) != player:
                    continue
                for dr, dc in DIRS:
                    prev_r, prev_c = row - dr, col - dc
                    if board.in_bounds(prev_r, prev_c) and board.get(prev_r, prev_c) == player:
                        continue

                    cells: list[Tuple[int, int]] = []
                    cur_r, cur_c = row, col
                    while board.in_bounds(cur_r, cur_c) and board.get(cur_r, cur_c) == player:
                        cells.append((cur_r, cur_c))
                        cur_r += dr
                        cur_c += dc

                    if len(cells) >= 5:
                        winning_lines.append(set(cells))

        if not winning_lines:
            return False

        opp = opponent(player)
        for line in winning_lines:
            can_break = False
            for row in range(Board.SIZE):
                for col in range(Board.SIZE):
                    if not board.is_empty(row, col):
                        continue
                    if Rules.is_double_free_three(board, row, col, opp) and Rules.captures_from_move(board, row, col, opp) == 0:
                        continue

                    captured = Rules._captured_line_stones_from_move(board, row, col, opp)
                    if any(cell in line for cell in captured):
                        can_break = True
                        break
                if can_break:
                    break

            if not can_break:
                return True

        return False

    @staticmethod
    def check_win_by_capture(board: Board, player: Cell) -> bool:
        return board.get_captures(player) >= 5

    @staticmethod
    def is_win(board: Board, player: Cell) -> bool:
        return Rules.check_win_by_capture(board, player) or Rules.check_win_by_alignment(board, player)

    @staticmethod
    def count_free_threes(board: Board, row: int, col: int, player: Cell) -> int:
        if not board.in_bounds(row, col):
            return 0

        should_unset = False
        if board.is_empty(row, col):
            board.set(row, col, player)
            should_unset = True
        elif board.get(row, col) != player:
            return 0

        free_threes = 0
        for dr, dc in DIRS:
            line, center = Rules._line_signature(board, row, col, player, dr, dc)
            found_in_direction = False

            for pattern in Rules.FREE_THREE_PATTERNS:
                span = len(pattern)
                for start in range(0, len(line) - span + 1):
                    if not (start <= center < start + span):
                        continue
                    segment = line[start : start + span]
                    if segment == pattern:
                        found_in_direction = True
                        break
                if found_in_direction:
                    break

            if found_in_direction:
                free_threes += 1

        if should_unset:
            board.set(row, col, EMPTY)

        return free_threes

    @staticmethod
    def is_double_free_three(board: Board, row: int, col: int, player: Cell) -> bool:
        return Rules.count_free_threes(board, row, col, player) >= 2

    @staticmethod
    def is_legal_move(board: Board, row: int, col: int, player: Cell) -> bool:
        if not board.in_bounds(row, col):
            return False
        if not board.is_empty(row, col):
            return False
        if Rules.is_double_free_three(board, row, col, player) and Rules.captures_from_move(board, row, col, player) == 0:
            return False
        return True
