#pragma once
#include <utility>
#include "Board.hpp"

class Player {
public:
    virtual ~Player() = default;

    virtual std::pair<int,int> getMove() = 0;
    virtual Board::Cell getColor() const = 0;
};