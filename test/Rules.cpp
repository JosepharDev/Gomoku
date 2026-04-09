#include "Rules.hpp"

int Rules::applyMove(Board& board, int row, int col, Cell player){
    board.set(row, col, player); // Place the stone: It first updates the board with the player's new move.
    int captured = performCaptures(board, row, col, player); // Execute Captures: It calls the helper function to scan for and remove any captured stones, returning how many pairs were taken
    board.addCaptures(player, captured); // Update Score: It updates the board's state to keep track of how many captures this player has made (in Pente, capturing 5 pairs wins the game).
    return captured;
}



// It figures out who the opponent is.
// It iterates through DIRS (which is likely a list of directions, e.g., {0, 1} for right, {1, 0} for down, etc.).
// dr (delta row) and dc (delta column) dictate the direction of the current scan.
int Rules::performCaptures(Board& board, int row, int col, Cell player)
{
    Cell opp = opponent(player);
    int pairs = 0;
    
    for (auto& d : DIRS)
    {
        int dr = d[0], dc = d[1];
        // check pattern: [player] at (row, col), then opp, opp, player
        // ex ; look forward 3 steps
        // It calculates the coordinates for the next three cells in the current direction.
        // It then uses an if statement to check:
        // Are we still on the board?
        // Is step 1 the opponent?
        // Is step 2 the opponent?
        // Is step 3 the player?
        // If yes, it sets cells 1 and 2 to EMPTY and increments the captured pairs.
        int r1 = row + dr, c1 = col + dc; // 1 step away
        int r2 = row + 2*dr, c2 = col + 2*dc; // 2 step away
        int r3 = row + 3*dr, c3 = col + 3*dc; // 3 step away

        if (board.inBounds(r3, c3)
            && board.get(r1,c1) == opp
            && board.get(r2, c2) == opp
            && board.get(r3, c3) == player)
        {
            board.set(r1, c1, EMPTY);
            board.set(r2, c2, EMPTY);
            pairs++;
        }

        // also check backward: [player] at (row, col), look -1, -2, -3
        // It repeats the exact same logic, but subtracts the deltas to look in the completely opposite direction.
        int rb1 = row - dr, cb1 = col - dc;
        int rb2 = row - 2*dr, cb2 = col - 2*dc;
        int rb3 = row - 3*dr, cb3 = col - 3*dc;

        if (board.inBounds(rb3, cb3)
            && board.get(rb1, cb1) == opp
            && board.get(rb2, cb2) == opp
            && board.get(rb3, cb3) == player)
        {
            board.set(rb1, cb1, EMPTY);
            board.set(rb2, cb2, EMPTY);
            pairs++;
        }
    }
    return pairs;
}

//
//  Win by Alignment (with Endgame capture)
//

int Rules::countInDir(const Board& b, int r, int c, Cell p, int dr, int dc){
    int count = 0;
    int nr = r + dr, nc = c + dc;
    while (b.inBounds(nr, nc) && b.get(nr, nc) == p){
        count++;
        nr += dr; nc += dc;
    }
    return count;
}

bool Rules::checkWinByAlignment(const Board& board, Cell player){
    // check if player has >=  5 in a row AND opponent can't break it by capture
    // (simplified: full endgame capture check is a deeper validation)
    for (int r = 0; r < Board::SIZE; ++r){
        for (int c = 0; c < Board::SIZE; ++c){
            if (board.get(r, c) != player) continue;
            for (auto& d : DIRS){
                int len = 1
                    + countInDir(board, r, c, player, d[0], d[1])
                    + countInDir(board, r, c, player, -d[0], -d[1]);
                if (len >= 5) return true;
            }
        }
    }
    return false;
}

bool Rules::checkWinByCapture(const Board& board, Cell player){
    return board.getCaptures(player) >= 5; // 5 pairs = 10 stones
}

bool Rules::isWin(const Board& board, Cell player){
    return checkWinByCapture(board, player) || checkWinByAlignment(board, player);
}



//
// Double Free-Three
// This is the trickiest rule. A free-three is 3 stones in a row that can become an open four (4 stones with both ends free). A double-three is placing one stone that creates two such free-threes simultaneously.
//



bool Rules::isDoubleFreeThree(const Board& board, int row, int col, Cell player){
    return Rules::countFreeThrees(board, row, col, player) >= 2;
}

int Rules::countFreeThrees(const Board& board, int row, int col, Cell player){
    // Temporarily place the stone
    // If the AI looks 4 turns ahead, it will copy the board millions of times.
    // Instead of cloning the whole board, just place the piece on the actual board, run your checks, and take it off before returning the result.
    // remove the const qualifier from the board parameter
    Board tmp = board;
    tmp.set(row, col, player);

    int freeThrees = 0;
    for (auto& d : DIRS){
        int dr = d[0], dc = d[1];

        int fwd = countInDir(tmp, row, col, player, dr, dc);
        int bwd = countInDir(tmp, row, col, player, -dr, -dc);
        int total = 1 + fwd + bwd;

        if (total != 3) continue;

        int endFwdR = row + (fwd + 1) * dr;
        int endFwdC = col + (fwd + 1) * dc;
        int endBwdR = row - (bwd + 1) * dr;
        int endBwdC = col - (bwd + 1) * dc;

        bool openFwd = tmp.inBounds(endFwdR, endFwdC) && tmp.isEmpty(endFwdR, endFwdC);
        bool openBwd = tmp.inBounds(endBwdR, endBwdC) && tmp.isEmpty(endBwdR, endBwdC);

        if (openFwd && openBwd)
            freeThrees++;
    }
    return freeThrees;
}

bool Rules::isLegalMove(const Board& board, int row, int col, Cell player){
    if (!board.inBounds(row, col)) return false;
    if (!board.isEmpty(row, col)) return false;
    // Exception: double-three is OK if it results from a capture
    // (check separately - for row flag it)
    if (isDoubleFreeThree(board, row, col, player)) return false;

    return true;
}
