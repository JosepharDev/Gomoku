from __future__ import annotations

import time
from dataclasses import dataclass
from math import inf

from .board import Board, Cell, Move, opponent
from .heuristic import Heuristic
from .rules import Rules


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
