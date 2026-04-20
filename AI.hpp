
#pragma once

#include "Board.hpp"

struct Point
{
    int x;
    int y;
};


class ai
{
private:
    /* data */
public:
    ai(/* args */);
    ~ai();


    Point bestMove(Board &board);


};

