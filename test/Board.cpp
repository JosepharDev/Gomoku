#include "Board.hpp"
#include <algorithm>

Board::Board() : cells_{}, blackCaptures_(0), whiteCaptures_(0)
{
    cells_.fill(EMPTY);
}

Cell Board::get(int r, int c) const {
    return static_cast<Cell>(cells_[idx(r,c)]);
}

void Board::set(int r, int c, Cell cell)
{
    cells_[idx(r, c)] = cell;
}

bool Board::inBounds(int r, int c) const {
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE;
}

bool Board::isEmpty(int r, int c) const {
    return get(r, c) == EMPTY;
}
void Board::addCaptures(Cell player, int n){
    if (player == BLACK) blackCaptures_ += n;
    else whiteCaptures_ += n;
}

int Board::getCaptures(Cell player) const {
    return (player == BLACK) ? blackCaptures_ : whiteCaptures_;
}

Board Board::clone() const {
    return *this;
}

// move generator that returns empty cells within a radius of 2 from any existing stone
std::vector<Move> Board::getCandidateMoves(Cell currentPlayer) const {
    std::array<bool, SIZE * SIZE> seen{}; // A 1D array used to keep track of which empty cells have already been added to the candidate list. This prevents adding the same empty cell twice if it sits between two different stones.
    std::vector<Move> moves;
    moves.reserve(64); // Pre-allocates memory for 64 moves. This is a performance optimization to prevent the vector from constantly resizing itself as moves are added.

    bool anyStone = false;
    // The code iterates through every cell on the board.
    for (int r = 0; r < SIZE; ++r)
    {
        for (int c = 0; c < SIZE; ++c)
        {
            if (cells_[idx(r, c)] == EMPTY) continue; // If the cell is EMPTY, it skips it.
            anyStone = true; // If it finds a piece, it marks anyStone = true (which matters for the very end of the function).
            // mark neighbors withing raduis 2
            // Once a stone is found, it loops from -2 to +2 for both rows (dr) and columns (dc). This effectively draws a 5x5 square centered on the stone it just found.
            for (int dr = -2; dr <= 2; ++dr)
            {
                for (int dc = -2; dc <= 2; ++dc)
                {
                    int nr = r + dr, nc = c + dc;
                    if (!inBounds(nr, nc)) continue; // Ensures the 5x5 square doesn't check off the edge of the board.
                    if (cells_[idx(nr, nc)] != EMPTY) continue; // We are looking for places to play, so we only care about empty squares
                    if (seen[idx(nr, nc)]) continue;
                    seen[idx(nr, nc)] = true; // Checks if we already added this empty square while evaluating a different stone nearby.
                    moves.push_back({nr, nc}); // It marks the cell as "seen" and adds it to the candidate moves list.
                }
            }
        }
    }
    // if there is not stone on the board, play at the center
    if (!anyStone)
        moves.push_back({SIZE / 2, SIZE / 2});
    // If the loops finish and anyStone is still false, it means the board is completely empty (turn 1). In this case, the AI forces the first move to be played exactly in the center of the board (SIZE / 2, SIZE / 2), which is the strongest opening move in most grid games.

    return moves;
}

// The Heuristic: In games like Gomoku, it is almost always a bad idea to place a stone completely isolated from the action. Good moves happen near existing stones.
// The Solution: This code drastically optimizes the AI by pruning the search space. Instead of returning every empty cell, it only returns empty cells that are within a "radius of 2" (a 5x5 grid) around any stone currently on the board. This makes the AI exponentially faster while still considering all the strategically relevant moves.