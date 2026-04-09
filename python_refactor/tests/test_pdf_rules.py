import unittest
import time

from gomoku_py.ai import AI
from gomoku_py.board import BLACK, WHITE, Board
from gomoku_py.rules import Rules


class TestPdfRules(unittest.TestCase):
    PDF_MOVE_TIME_LIMIT_MS = 500.0

    def test_double_three_forbidden_without_capture(self):
        board = Board()
        board.set(10, 9, BLACK)
        board.set(10, 11, BLACK)
        board.set(9, 10, BLACK)
        board.set(11, 10, BLACK)

        self.assertTrue(Rules.is_double_free_three(board, 10, 10, BLACK))
        self.assertEqual(Rules.captures_from_move(board, 10, 10, BLACK), 0)
        self.assertFalse(Rules.is_legal_move(board, 10, 10, BLACK))

    def test_double_three_allowed_when_move_captures(self):
        board = Board()
        board.set(10, 9, BLACK)
        board.set(10, 11, BLACK)
        board.set(9, 10, BLACK)
        board.set(11, 10, BLACK)

        board.set(9, 9, WHITE)
        board.set(8, 8, WHITE)
        board.set(7, 7, BLACK)

        self.assertTrue(Rules.is_double_free_three(board, 10, 10, BLACK))
        self.assertGreater(Rules.captures_from_move(board, 10, 10, BLACK), 0)
        self.assertTrue(Rules.is_legal_move(board, 10, 10, BLACK))

    def test_split_free_three_pattern_xx_x_is_detected(self):
        board = Board()
        board.set(10, 9, BLACK)
        board.set(10, 10, BLACK)

        self.assertGreaterEqual(Rules.count_free_threes(board, 10, 12, BLACK), 1)

    def test_split_free_three_pattern_x_xx_is_detected(self):
        board = Board()
        board.set(10, 9, BLACK)
        board.set(10, 12, BLACK)

        self.assertGreaterEqual(Rules.count_free_threes(board, 10, 11, BLACK), 1)

    def test_endgame_capture_blocks_alignment_win(self):
        board = Board()
        for col in range(5, 10):
            board.set(10, col, BLACK)

        board.set(11, 7, BLACK)
        board.set(12, 7, WHITE)

        self.assertFalse(Rules.check_win_by_alignment(board, BLACK))

    def test_ai_time_metrics_are_tracked(self):
        board = Board()
        ai = AI(depth=1)

        ai.find_best_move(board, WHITE)
        ai.find_best_move(board, WHITE)

        self.assertGreaterEqual(ai.last_time_ms, 0.0)
        self.assertEqual(ai.move_count, 2)
        self.assertGreaterEqual(ai.avg_time_ms, 0.0)

    def test_ai_depth_10_respects_pdf_time_limit(self):
        board = Board()
        for row in range(Board.SIZE):
            for col in range(Board.SIZE):
                if row == Board.SIZE // 2 and col == Board.SIZE // 2:
                    continue
                board.set(row, col, BLACK if (row + col) % 2 == 0 else WHITE)
        ai = AI(depth=10)

        start = time.perf_counter()
        move = ai.find_best_move(board, WHITE)
        elapsed_ms = (time.perf_counter() - start) * 1000.0

        self.assertTrue(board.in_bounds(move.row, move.col))
        self.assertEqual((move.row, move.col), (Board.SIZE // 2, Board.SIZE // 2))
        self.assertLessEqual(ai.last_time_ms, self.PDF_MOVE_TIME_LIMIT_MS)
        self.assertLessEqual(elapsed_ms, self.PDF_MOVE_TIME_LIMIT_MS)

    def test_appendix_move_does_not_immediately_lose_pair(self):
        board = Board()
        board.set(9, 8, WHITE)
        board.set(9, 9, BLACK)
        board.set(9, 10, BLACK)

        self.assertTrue(Rules.is_legal_move(board, 9, 11, BLACK))
        Rules.apply_move(board, 9, 11, BLACK)

        self.assertEqual(board.get(9, 9), BLACK)
        self.assertEqual(board.get(9, 10), BLACK)
        self.assertEqual(board.get_captures(BLACK), 0)


if __name__ == "__main__":
    unittest.main()
