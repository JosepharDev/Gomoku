#pragma once

class Board {
    public:
        static const int SIZE = 19;
        enum Cell {EMPTY, BLACK, WHITE};
        Board();

        Cell getCell(int x, int y) const;

        bool checkWin(int x, int y, Cell player);
        void reset();
        bool isDoubleThreeForbidden(int x, int y, Cell player);
        bool placeMove(int x, int y, Cell player);
        Cell grid[SIZE][SIZE]; // 
    private:
};