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
        int performCapture(int x, int y, Cell player);
        int getCapture(Cell player) const;
        void addCapture(Cell player, int stones);
        void swapColors();
        bool canBreakFiveByCapture(int x, int y, Cell player) const;

        Cell grid[SIZE][SIZE];
    private:
        int blackCaptures;
        int whiteCaptures;

        static Cell opponent(Cell player);
        static bool inBounds(int x, int y);
};