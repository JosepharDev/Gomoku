
#pragma once

#include "Board.hpp"
#include <utility>


class AI {
public:
    std::pair<int, int> findBestMove(const Board& board, Board::Cell aiPlayer);
};

