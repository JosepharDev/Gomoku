from __future__ import annotations

from dataclasses import dataclass
import time

import pygame

from .ai import AI
from .board import BLACK, EMPTY, WHITE, Board, Cell, opponent
from .rules import Rules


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
