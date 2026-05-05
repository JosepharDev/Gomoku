#include "Board.hpp"
#include <string>

Board::Board() {
    reset();
}

void Board::reset(){
    for (int i = 0; i < SIZE; i++){
        for (int j = 0; j < SIZE; j++){
            grid[i][j] = EMPTY;
        }
    }
    blackCaptures = 0;
    whiteCaptures = 0;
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

Board::Cell Board::opponent(Cell player) {
    return (player == BLACK) ? WHITE : BLACK;
}

bool Board::inBounds(int x, int y) {
    return x >= 0 && y >= 0 && x < SIZE && y < SIZE;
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

int Board::performCapture(int x, int y, Cell player) {
    const Cell opp = opponent(player);
    const int directions[4][2] = {
        {1, 0},
        {0, 1},
        {1, 1},
        {1, -1}
    };

    int capturedStones = 0;

    for (int d = 0; d < 4; d++) {
        const int dx = directions[d][0];
        const int dy = directions[d][1];

        int x1 = x + dx;
        int y1 = y + dy;
        int x2 = x + 2 * dx;
        int y2 = y + 2 * dy;
        int x3 = x + 3 * dx;
        int y3 = y + 3 * dy;

        if (inBounds(x1, y1) && inBounds(x2, y2) && inBounds(x3, y3)
            && grid[x1][y1] == opp && grid[x2][y2] == opp && grid[x3][y3] == player) {
            grid[x1][y1] = EMPTY;
            grid[x2][y2] = EMPTY;
            capturedStones += 2;
        }

        x1 = x - dx;
        y1 = y - dy;
        x2 = x - 2 * dx;
        y2 = y - 2 * dy;
        x3 = x - 3 * dx;
        y3 = y - 3 * dy;

        if (inBounds(x1, y1) && inBounds(x2, y2) && inBounds(x3, y3)
            && grid[x1][y1] == opp && grid[x2][y2] == opp && grid[x3][y3] == player) {
            grid[x1][y1] = EMPTY;
            grid[x2][y2] = EMPTY;
            capturedStones += 2;
        }
    }

    return capturedStones;
}

int Board::getCapture(Cell player) const {
    if (player == BLACK)
        return blackCaptures;
    if (player == WHITE)
        return whiteCaptures;
    return 0;
}

void Board::addCapture(Cell player, int stones) {
    if (stones <= 0)
        return;
    if (player == BLACK)
        blackCaptures += stones;
    else if (player == WHITE)
        whiteCaptures += stones;
}

void Board::swapColors() {
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if (grid[x][y] == BLACK)
                grid[x][y] = WHITE;
            else if (grid[x][y] == WHITE)
                grid[x][y] = BLACK;
        }
    }

    const int tmp = blackCaptures;
    blackCaptures = whiteCaptures;
    whiteCaptures = tmp;
}

bool Board::canBreakFiveByCapture(int x, int y, Cell player) const {
    const Cell opp = opponent(player);
    const int directions[4][2] = {
        {1, 0},
        {0, 1},
        {1, 1},
        {1, -1}
    };

    bool critical[SIZE][SIZE] = {};
    bool hasFive = false;

    for (int d = 0; d < 4; d++) {
        const int dx = directions[d][0];
        const int dy = directions[d][1];

        int minK = 0;
        while (inBounds(x + (minK - 1) * dx, y + (minK - 1) * dy)
               && grid[x + (minK - 1) * dx][y + (minK - 1) * dy] == player) {
            minK--;
        }

        int maxK = 0;
        while (inBounds(x + (maxK + 1) * dx, y + (maxK + 1) * dy)
               && grid[x + (maxK + 1) * dx][y + (maxK + 1) * dy] == player) {
            maxK++;
        }

        const int segmentLength = maxK - minK + 1;
        if (segmentLength < 5)
            continue;

        hasFive = true;
        const int startMin = (minK > -4) ? minK : -4;
        const int startMax = (maxK - 4 < 0) ? (maxK - 4) : 0;

        for (int start = startMin; start <= startMax; start++) {
            for (int t = 0; t < 5; t++) {
                const int sx = x + (start + t) * dx;
                const int sy = y + (start + t) * dy;
                if (inBounds(sx, sy))
                    critical[sx][sy] = true;
            }
        }
    }

    if (!hasFive)
        return false;

    for (int mx = 0; mx < SIZE; mx++) {
        for (int my = 0; my < SIZE; my++) {
            if (grid[mx][my] != EMPTY)
                continue;

            for (int d = 0; d < 4; d++) {
                const int dx = directions[d][0];
                const int dy = directions[d][1];

                int x1 = mx + dx;
                int y1 = my + dy;
                int x2 = mx + 2 * dx;
                int y2 = my + 2 * dy;
                int x3 = mx + 3 * dx;
                int y3 = my + 3 * dy;

                if (inBounds(x1, y1) && inBounds(x2, y2) && inBounds(x3, y3)
                    && grid[x1][y1] == player && grid[x2][y2] == player && grid[x3][y3] == opp
                    && (critical[x1][y1] || critical[x2][y2])) {
                    return true;
                }

                x1 = mx - dx;
                y1 = my - dy;
                x2 = mx - 2 * dx;
                y2 = my - 2 * dy;
                x3 = mx - 3 * dx;
                y3 = my - 3 * dy;

                if (inBounds(x1, y1) && inBounds(x2, y2) && inBounds(x3, y3)
                    && grid[x1][y1] == player && grid[x2][y2] == player && grid[x3][y3] == opp
                    && (critical[x1][y1] || critical[x2][y2])) {
                    return true;
                }
            }
        }
    }

    return false;
}

static bool matchPattern(const std::string& line, int start, const char* pattern) {
    for (int i = 0; pattern[i] != '\0'; i++) {
        if (line[start + i] != pattern[i])
            return false;
    }
    return true;
}

bool isOpenThreeDir(const Board::Cell grid[Board::SIZE][Board::SIZE], int x, int y, int dx, int dy, Board::Cell player){
    std::string line;
    line.reserve(9);

    for (int k = -4; k <= 4; k++) {
        const int nx = x + k * dx;
        const int ny = y + k * dy;

        if (nx < 0 || ny < 0 || nx >= Board::SIZE || ny >= Board::SIZE) {
            line.push_back('O');
            continue;
        }

        if (grid[nx][ny] == player)
            line.push_back('X');
        else if (grid[nx][ny] == Board::EMPTY)
            line.push_back('_');
        else
            line.push_back('O');
    }

    // Detect common free-three shapes that include the just-placed center stone.
    // Center stone is at line index 4 due to range k=[-4..4].
    static const char* patterns[] = {
        "_XXX_",   // straight open three
        "_XX_X_",  // broken open three
        "_X_XX_"   // mirrored broken open three
    };

    for (const char* pattern : patterns) {
        int length = 0;
        while (pattern[length] != '\0')
            length++;

        for (int start = 0; start + length <= 9; start++) {
            if (!matchPattern(line, start, pattern))
                continue;

            bool centerIncluded = false;
            for (int i = 0; i < length; i++) {
                if (pattern[i] == 'X' && start + i == 4) {
                    centerIncluded = true;
                    break;
                }
            }

            if (centerIncluded)
                return true;
        }
    }

    return false;
}

bool Board::isDoubleThreeForbidden(int x, int y, Cell player) {
    if (player != BLACK)
        return false;
    if (grid[x][y] != EMPTY)
        return true;
    // simulate move
    grid[x][y] = player;
    int openThrees = 0;
    const int directions[4][2] = {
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