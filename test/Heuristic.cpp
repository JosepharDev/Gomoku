#include "Heuristic.hpp"
#include "Rules.hpp"

int Heuristic::evaluate(const Board& board, Cell player) {
    return scoreForPlayer(board, player)
         - scoreForPlayer(board, opponent(player));
}

int Heuristic::scoreForPlayer(const Board& board, Cell player) {
    int total = 0;

    // reward captures (each pair is worth quite a lot - they contribute to win)
    total += board.getCaptures(player) * 500;

    // scan every line segment on the board
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (board.get(r, c) != player) continue;
            for (auto& d : DIRS) {
                // Only score in "forward" direction to avoid double-counting
                // (check that the previous cell is not the same player)
                int pr = r - d[0], pc = c - d[1];
                if (board.inBounds(pr, pc) && board.get(pr, pc) == player)
                    continue; // already counted this group
                total += scoreLine(board, r, c, d[0], d[1], player);
            }
        }
    }
    return total;
}

int Heuristic::scoreLine(const Board& board, int r, int c,
                          int dr, int dc, Cell player)
{
    int count = 0;

    // Count consecutive stones
    int nr = r, nc = c;
    while (board.inBounds(nr, nc) && board.get(nr, nc) == player) {
        count++;
        nr += dr; nc += dc;
    }

    if (count == 0) return 0;

    // Check openness of both ends
    // Back end (before the group)
    int backR = r - dr, backC = c - dc;
    bool openBack = board.inBounds(backR, backC)
                 && board.isEmpty(backR, backC);

    // Front end (after the group)
    bool openFront = board.inBounds(nr, nc)
                  && board.isEmpty(nr, nc);

    int opens = (openBack ? 1 : 0) + (openFront ? 1 : 0);

    // Score table
    if (count >= 5) return 1'000'000;

    if (count == 4) {
        if (opens == 2) return 100'000;  // open four — unblockable
        if (opens == 1) return  10'000;  // closed four
        return 0;
    }
    if (count == 3) {
        if (opens == 2) return  5'000;
        if (opens == 1) return  1'000;
        return 0;
    }
    if (count == 2) {
        if (opens == 2) return    100;
        if (opens == 1) return     10;
        return 0;
    }
    if (count == 1) {
        if (opens == 2) return      5;
        return 0;
    }
    return 0;
}