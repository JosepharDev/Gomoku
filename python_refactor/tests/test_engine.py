import unittest

from gomoku_py.ai import AI
from gomoku_py.board import BLACK, WHITE, Board
from gomoku_py.rules import Rules


class TestEngine(unittest.TestCase):
    def test_alignment_win(self):
        board = Board()
        for col in range(5):
            Rules.apply_move(board, 9, col, BLACK)
        self.assertTrue(Rules.is_win(board, BLACK))

    def test_capture_increments_score(self):
        board = Board()
        board.set(9, 10, WHITE)
        board.set(9, 11, WHITE)
        board.set(9, 12, BLACK)
        Rules.apply_move(board, 9, 9, BLACK)
        self.assertEqual(board.get_captures(BLACK), 1)
        self.assertEqual(board.get(9, 10), 0)
        self.assertEqual(board.get(9, 11), 0)
        self.assertEqual(board.get(9, 12), BLACK)

    def test_ai_returns_legal_move(self):
        board = Board()
        ai = AI(depth=1)
        move = ai.find_best_move(board, WHITE)
        self.assertTrue(board.in_bounds(move.row, move.col))


if __name__ == "__main__":
    unittest.main()
