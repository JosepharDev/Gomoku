#include "Board.hpp"

Board::Board() {
    reset();
}

void Board::reset(){
    for (int i = 0; i < SIZE; i++){
        for (int j = 0; j < SIZE; j++){
            grid[i][j] = EMPTY;
        }
    }
}

bool Board::placeMove(int x, int y, Cell player){
    if (x < 0 || y < 0 || x >= SIZE || y >= SIZE)
        return false;
    if (grid[x][y] != EMPTY)
        return false;

    grid[x][y] = player;
    return true; 
}

Board::Cell Board::getCell(int x, int y) const {
    return grid[x][y];
}

static int countDirection(const Board::Cell grid[Board::SIZE][Board::SIZE], int x, int y, int dx, int dy, Board::Cell player){
    int count = 0;
    int i = x + dx;
    int j = y + dy;

    while (i >= 0 && j >= 0 && i < Board::SIZE && j < Board::SIZE && grid[i][j] == player){
        count++;
        i += dx;
        j += dy;
    }
    return count;
}

bool Board::checkWin(int x, int y, Cell player) {
    const int directions[4][2] = {
        {1, 0}, // horizontal
        {0, 1}, // vertical
        {1, 1}, // diagonal 
        {1, -1}, // diagonal /
    };
    for (int d = 0; d < 4; d++){
        int dx = directions[d][0];
        int dy = directions[d][1];
        int count = 1;

        count += countDirection(grid, x, y, dx, dy, player);
        count += countDirection(grid, x, y, -dx, -dy, player);

        if (count >= 5)
            return true;
    }
    return false;
}

bool isOpenThreeDir(const Board::Cell grid[Board::SIZE][Board::SIZE], int x, int y, int dx, int dy, Board::Cell player){
    int count = 1;
    int left = countDirection(grid, x, y, -dx, -dy, player);
    int right = countDirection(grid, x, y, dx, dy, player);

    count += left + right;
    if (count != 3)
        return false;
    //check open end
    int lx = x - (left + 1) * dx;
    int ly = y - (left + 1) * dy;

    int rx = x + (right + 1) * dx;
    int ry = y + (right + 1) * dy;

    bool leftOpen = (lx >= 0 && ly >= 0 && lx < Board::SIZE && ly < Board::SIZE && grid[lx][ly] == Board::EMPTY);
    bool rightOpen = (rx >= 0 && ry >= 0 && rx < Board::SIZE && ry < Board::SIZE && grid[rx][ry] == Board::EMPTY);
    return leftOpen && rightOpen;
}

bool Board::isDoubleThreeForbidden(int x, int y, Cell player) {
    if (player != BLACK)
        return false;
    if (grid[x][y] != EMPTY)
        return true;
    // simulate move
    grid[x][y] = player;
    int openThrees = 0;
    const int directions[4][3] = {
        {1, 0},
        {0, 1},
        {1, 1},
        {1, -1}
    };
    for (int d = 0; d < 4; d++) {
        if (isOpenThreeDir(grid, x, y, directions[d][0], directions[d][1], player)){
            openThrees++;
        }
    }
    // undo move
    grid[x][y] = EMPTY;
    return openThrees >= 2;
}