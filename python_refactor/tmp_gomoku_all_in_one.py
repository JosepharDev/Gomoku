
from __future__ import annotations

import argparse
import time
from dataclasses import dataclass
from math import inf
from typing import List, Optional, Set, Tuple

try:
    import pygame
except ImportError:
    pygame = None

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

from dataclasses import dataclass
from typing import Set, Tuple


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

import time
from dataclasses import dataclass
from math import inf



@dataclass
class TTEntry:
    depth: int
    score: int
    flag: str


class AI:
    def __init__(self, depth: int = 10) -> None:
        self.max_depth = depth
        self.last_time_ms = 0.0
        self.total_time_ms = 0.0
        self.move_count = 0
        self.transposition_table: dict[tuple, TTEntry] = {}

    @property
    def avg_time_ms(self) -> float:
        if self.move_count == 0:
            return 0.0
        return self.total_time_ms / self.move_count

    def find_best_move(self, board: Board, player: Cell) -> Move:
        start = time.perf_counter()
        best_score = -inf
        best_move = Move(-1, -1)
        self.transposition_table.clear()

        candidates = board.get_candidate_moves(player)
        candidates.sort(key=lambda move: self._ordering_score(board, move, player), reverse=True)

        alpha, beta = -inf, inf

        for move in candidates:
            if not Rules.is_legal_move(board, move.row, move.col, player):
                continue

            record = Rules.apply_move_record(board, move.row, move.col, player)
            score = self._minimax(board, self.max_depth - 1, alpha, beta, False, player)
            Rules.undo_move(board, record)

            if score > best_score:
                best_score = score
                best_move = move

            alpha = max(alpha, best_score)

        self.last_time_ms = (time.perf_counter() - start) * 1000.0
        self.total_time_ms += self.last_time_ms
        self.move_count += 1
        return best_move

    def _ordering_score(self, board: Board, move: Move, player: Cell) -> int:
        if not Rules.is_legal_move(board, move.row, move.col, player):
            return -10**9
        record = Rules.apply_move_record(board, move.row, move.col, player)
        score = Heuristic.evaluate(board, player)
        Rules.undo_move(board, record)
        return score

    def _tt_key(self, board: Board, current_player: Cell) -> tuple:
        return (tuple(board.cells), board.black_captures, board.white_captures, current_player)

    def _minimax(
        self,
        board: Board,
        depth: int,
        alpha: float,
        beta: float,
        is_maximizing: bool,
        ai_player: Cell,
    ) -> int:
        current_player = ai_player if is_maximizing else opponent(ai_player)
        alpha_orig = alpha
        beta_orig = beta

        tt_key = self._tt_key(board, current_player)
        tt_entry = self.transposition_table.get(tt_key)
        if tt_entry and tt_entry.depth >= depth:
            if tt_entry.flag == "exact":
                return tt_entry.score
            if tt_entry.flag == "lower":
                alpha = max(alpha, tt_entry.score)
            elif tt_entry.flag == "upper":
                beta = min(beta, tt_entry.score)
            if alpha >= beta:
                return tt_entry.score

        if Rules.is_win(board, ai_player):
            return 1_000_000 + depth
        if Rules.is_win(board, opponent(ai_player)):
            return -1_000_000 - depth
        if depth == 0:
            return Heuristic.evaluate(board, ai_player)

        candidates = board.get_candidate_moves(current_player)
        if not candidates:
            return Heuristic.evaluate(board, ai_player)

        if is_maximizing:
            best = -inf
            for move in candidates:
                if not Rules.is_legal_move(board, move.row, move.col, current_player):
                    continue
                record = Rules.apply_move_record(board, move.row, move.col, current_player)
                best = max(best, self._minimax(board, depth - 1, alpha, beta, False, ai_player))
                Rules.undo_move(board, record)
                alpha = max(alpha, best)
                if beta <= alpha:
                    break
            best_int = int(best)
            flag = "exact"
            if best_int <= alpha_orig:
                flag = "upper"
            elif best_int >= beta_orig:
                flag = "lower"
            self.transposition_table[tt_key] = TTEntry(depth=depth, score=best_int, flag=flag)
            return best_int

        best = inf
        for move in candidates:
            if not Rules.is_legal_move(board, move.row, move.col, current_player):
                continue
            record = Rules.apply_move_record(board, move.row, move.col, current_player)
            best = min(best, self._minimax(board, depth - 1, alpha, beta, True, ai_player))
            Rules.undo_move(board, record)
            beta = min(beta, best)
            if beta <= alpha:
                break
        best_int = int(best)
        flag = "exact"
        if best_int <= alpha_orig:
            flag = "upper"
        elif best_int >= beta_orig:
            flag = "lower"
        self.transposition_table[tt_key] = TTEntry(depth=depth, score=best_int, flag=flag)
        return best_int

from typing import Optional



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

from dataclasses import dataclass
import time




@dataclass
class Colors:
    board = (220, 179, 92)
    line = (20, 20, 20)
    black = (20, 20, 20)
    white = (240, 240, 240)
    text = (25, 25, 25)
    panel = (245, 234, 205)
    overlay = (0, 0, 0, 140)


class GomokuPygame:
    cell_size = 34
    margin = 34
    side_panel = 240
    stone_radius = 13

    def __init__(self, ai_depth: int = 2) -> None:
        pygame.init()
        pygame.display.set_caption("Gomoku Python Refactor")

        self.board = Board()
        self.current_player: Cell = BLACK
        self.game_over = False
        self.winner: Cell = EMPTY
        self.vs_ai = False
        self.ai = AI(depth=ai_depth)
        self.hint_ai = AI(depth=ai_depth)
        self.last_move_actor = "-"
        self.last_move_time_ms = 0.0
        self.hint_move: tuple[int, int] | None = None
        self.hint_time_ms = 0.0

        board_px = self.margin * 2 + self.cell_size * (Board.SIZE - 1)
        self.width = board_px + self.side_panel
        self.height = board_px
        self.screen = pygame.display.set_mode((self.width, self.height))
        self.clock = pygame.time.Clock()

        self.font = pygame.font.SysFont("DejaVu Sans", 20)
        self.small_font = pygame.font.SysFont("DejaVu Sans", 16)
        self.big_font = pygame.font.SysFont("DejaVu Sans", 34, bold=True)

    def reset(self) -> None:
        self.board = Board()
        self.current_player = BLACK
        self.game_over = False
        self.winner = EMPTY
        self.last_move_actor = "-"
        self.last_move_time_ms = 0.0
        self.hint_move = None
        self.hint_time_ms = 0.0

    def grid_to_pixel(self, row: int, col: int) -> tuple[int, int]:
        x = self.margin + col * self.cell_size
        y = self.margin + row * self.cell_size
        return x, y

    def pixel_to_grid(self, x: int, y: int) -> tuple[int, int]:
        col = round((x - self.margin) / self.cell_size)
        row = round((y - self.margin) / self.cell_size)
        return row, col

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

    def try_play(self, row: int, col: int) -> bool:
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
        self.last_move_actor = "AI"
        self.last_move_time_ms = self.ai.last_time_ms
        self.hint_move = None
        if move.row == -1:
            self.game_over = True
            self.winner = EMPTY
            return
        Rules.apply_move(self.board, move.row, move.col, WHITE)
        self.check_terminal()
        if not self.game_over:
            self.current_player = BLACK

    def draw_grid(self) -> None:
        for i in range(Board.SIZE):
            x0, y = self.grid_to_pixel(i, 0)
            x1, _ = self.grid_to_pixel(i, Board.SIZE - 1)
            pygame.draw.line(self.screen, Colors.line, (x0, y), (x1, y), 1)

            x, y0 = self.grid_to_pixel(0, i)
            _, y1 = self.grid_to_pixel(Board.SIZE - 1, i)
            pygame.draw.line(self.screen, Colors.line, (x, y0), (x, y1), 1)

    def draw_stones(self) -> None:
        for row in range(Board.SIZE):
            for col in range(Board.SIZE):
                cell = self.board.get(row, col)
                if cell == EMPTY:
                    continue
                px, py = self.grid_to_pixel(row, col)
                color = Colors.black if cell == BLACK else Colors.white
                pygame.draw.circle(self.screen, color, (px, py), self.stone_radius)
                pygame.draw.circle(self.screen, Colors.line, (px, py), self.stone_radius, 1)

        if self.hint_move is not None:
            hr, hc = self.hint_move
            if self.board.in_bounds(hr, hc) and self.board.is_empty(hr, hc):
                hx, hy = self.grid_to_pixel(hr, hc)
                pygame.draw.circle(self.screen, (200, 30, 30), (hx, hy), 6, 2)

    def draw_side_panel(self) -> None:
        panel_x = self.width - self.side_panel
        pygame.draw.rect(self.screen, Colors.panel, (panel_x, 0, self.side_panel, self.height))

        mode = "vs AI" if self.vs_ai else "1v1"
        turn = "Black" if self.current_player == BLACK else "White"

        lines = [
            f"Mode: {mode}",
            f"Turn: {turn}",
            f"Black caps: {self.board.get_captures(BLACK)}",
            f"White caps: {self.board.get_captures(WHITE)}",
            f"Last move ({self.last_move_actor}):",
            f"{self.last_move_time_ms:.2f} ms",
            f"AI avg: {self.ai.avg_time_ms:.2f} ms",
            f"Hint: {self.hint_move if self.hint_move else '-'}",
            f"Hint time: {self.hint_time_ms:.2f} ms",
            "",
            "Controls:",
            "H = Hint (hotseat)",
            "R = Restart",
            "M = Toggle mode",
            "Q = Quit",
        ]

        y = 24
        for line in lines:
            surf = self.small_font.render(line, True, Colors.text)
            self.screen.blit(surf, (panel_x + 14, y))
            y += 24

    def draw_game_over_overlay(self) -> None:
        if not self.game_over:
            return

        overlay = pygame.Surface((self.width, self.height), pygame.SRCALPHA)
        overlay.fill(Colors.overlay)
        self.screen.blit(overlay, (0, 0))

        if self.winner == EMPTY:
            title = "Draw"
        elif self.winner == BLACK:
            title = "Black Wins!"
        else:
            title = "White Wins!"

        title_surf = self.big_font.render(title, True, (255, 255, 255))
        hint_surf = self.font.render("Press R to restart, M to switch mode", True, (255, 255, 255))

        self.screen.blit(title_surf, (self.width // 2 - title_surf.get_width() // 2, self.height // 2 - 44))
        self.screen.blit(hint_surf, (self.width // 2 - hint_surf.get_width() // 2, self.height // 2 + 4))

    def render(self) -> None:
        self.screen.fill(Colors.board)
        self.draw_grid()
        self.draw_stones()
        self.draw_side_panel()
        self.draw_game_over_overlay()
        pygame.display.flip()

    def handle_mouse(self, pos: tuple[int, int]) -> None:
        x, y = pos
        if x > self.width - self.side_panel:
            return
        if self.game_over:
            return
        if self.vs_ai and self.current_player == WHITE:
            return

        row, col = self.pixel_to_grid(x, y)
        if self.board.in_bounds(row, col):
            start = time.perf_counter()
            played = self.try_play(row, col)
            if played:
                self.last_move_actor = "Human"
                self.last_move_time_ms = (time.perf_counter() - start) * 1000.0
                self.hint_move = None

    def request_hint(self) -> None:
        if self.game_over:
            return
        if self.vs_ai:
            return

        move = self.hint_ai.find_best_move(self.board, self.current_player)
        self.hint_time_ms = self.hint_ai.last_time_ms
        if move.row == -1 or not self.board.in_bounds(move.row, move.col):
            self.hint_move = None
            return
        self.hint_move = (move.row, move.col)

    def handle_key(self, key: int) -> bool:
        if key == pygame.K_q:
            return False
        if key == pygame.K_r:
            self.reset()
        elif key == pygame.K_m:
            self.vs_ai = not self.vs_ai
            self.reset()
        elif key == pygame.K_h:
            self.request_hint()
        return True

    def run(self) -> None:
        running = True
        while running:
            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    running = False
                elif event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                    self.handle_mouse(event.pos)
                elif event.type == pygame.KEYDOWN:
                    running = self.handle_key(event.key)

            self.maybe_ai_turn()
            self.render()
            self.clock.tick(60)

        pygame.quit()

def main() -> None:
    parser = argparse.ArgumentParser(description="Gomoku all-in-one temporary file")
    parser.add_argument("--gui", action="store_true", help="Run pygame GUI instead of CLI")
    parser.add_argument("--ai-depth", type=int, default=2, help="AI search depth")
    args = parser.parse_args()

    if args.gui:
        GomokuPygame(ai_depth=args.ai_depth).run()
    else:
        GomokuCLI(ai_depth=args.ai_depth).run()


if __name__ == "__main__":
    main()
