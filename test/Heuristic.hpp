// The heuristic assigns a score to a board position without searching further. It answers: "How good is this board for me right now?"
// Pattern-based scoring
// Scan all lines on the board. For each contiguous group of your stones, score based on:
// 5 in a row =  Win  = ∞
// Open 4  (_XXXX_)  = Guaranteed win next move = 100,000
// Closed 4 (BXXXX_) = Forced defense = 10,000
// Open 3 (_XXX_)  =  Very dangerous  = 5,000
// Closed 3  = Manageable  = 1,000
// Open 2  =  Development  = 100

#pragma once
#include "Board.hpp"

class Heuristic {
    public:
        // positive = good for player, negative = bad
        static int evaluate(const Board& board, Cell player);
    
    private:
        static int scoreForPlayer(const Board& board, Cell player);
        static int scoreLine(const Board& board, int r, int c, int dr, int dc, Cell player);
};