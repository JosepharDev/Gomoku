#include "AI.hpp"

// AI::AI(/* args */)
// {
// }

// AI::~AI()
// {
// }



std::pair<int,int> AI::findBestMove(const Board& board, Board::Cell AIPlayer) {
    // temporary: random move or first empty cell
    for (int x = 0; x < Board::SIZE; x++) {
        for (int y = 0; y < Board::SIZE; y++) {
            if (board.getCell(x, y) == Board::EMPTY)
                return {x, y};
        }
    }
    return {-1, -1};
}