#pragma once
#include "Board.hpp"

constexpr int DIRS[4][2] = {
    {0,1}, // horizontal →
    {1,0}, // vertical  ↓
    {1,1}, // diagonal ↘
    {1, -1} // diagonal ↙
};


class Rules {
    public:
        // apply a move: place stone, perform captures, return number of pairs captured
        static int applyMove(Board& board, int row, int col, Cell player);

        // check all 4 directions for captures after placing at (row, col)
        static int performCaptures(Board &board, int row, int col, Cell player);

        // win condition checks
        static bool checkWinByAlignment(const Board& board, Cell player);
        static bool checkWinByCapture(const Board& board, Cell player);
        static bool isWin(const Board& board, Cell player);

        // Double-three check (before placing)
        static bool isDoubleFreeThree(const Board& board, int row, int col, Cell player);

        // Count free-threes created by placing at (row, col)
        static int countFreeThrees(const Board& board, int row, int col, Cell player);

        // move validity
        static bool isLegalMove(const Board& board, int row, int col, Cell player);

        // Count alignment length in one direction
        static int countInDir(const Board& board, int row, int col, Cell player, int dr, int dc);
};



// Rule [you][opp][opp][you] in any direction the opponent's pair is removed