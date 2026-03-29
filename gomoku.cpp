/*
 * Gomoku (Five-in-a-Row) — Minimax with Alpha-Beta Pruning
 *
 * Board: 15x15, standard Gomoku rules.
 * Black (AI) moves first by convention; you can flip roles.
 *
 * Compile:  g++ -O2 -std=c++17 -o gomoku gomoku.cpp
 * Run:      ./gomoku
 */

#include <iostream>
#include <array>
#include <vector>
#include <algorithm>
#include <limits>
#include <chrono>
#include <cassert>

// ─── Constants ────────────────────────────────────────────────────────────────

static constexpr int N        = 15;      // board size
static constexpr int WIN      = 5;       // stones in a row to win
static constexpr int INF      = 1'000'000'000;
static constexpr int WIN_SCORE= 100'000'000;

// Players
static constexpr int EMPTY = 0;
static constexpr int BLACK = 1;   // AI (maximiser)
static constexpr int WHITE = 2;   // Human (minimiser)

// 4 directions: horizontal, vertical, diag-down, diag-up
static constexpr int DX[4] = {1, 0, 1,  1};
static constexpr int DY[4] = {0, 1, 1, -1};

// ─── Board ────────────────────────────────────────────────────────────────────

using Board = std::array<std::array<int, N>, N>;

inline bool inBounds(int x, int y) {
    return x >= 0 && x < N && y >= 0 && y < N;
}

// ─── Win Detection ────────────────────────────────────────────────────────────

bool isWin(const Board& b, int player) {
    for (int x = 0; x < N; ++x)
        for (int y = 0; y < N; ++y) {
            if (b[x][y] != player) continue;
            for (int d = 0; d < 4; ++d) {
                int cnt = 1;
                for (int s = 1; s < WIN; ++s) {
                    int nx = x + DX[d]*s, ny = y + DY[d]*s;
                    if (!inBounds(nx, ny) || b[nx][ny] != player) break;
                    ++cnt;
                }
                if (cnt >= WIN) return true;
            }
        }
    return false;
}

// ─── Evaluation ───────────────────────────────────────────────────────────────
//
// Score a single direction segment of length WIN around position (cx, cy).
// Returns a score contribution for `player`.

static int scorePattern(const Board& b, int cx, int cy, int d, int player) {
    int opp  = (player == BLACK) ? WHITE : BLACK;
    int mine = 0, omine = 0, empty = 0;

    for (int s = -(WIN-1); s <= (WIN-1); ++s) {
        int nx = cx + DX[d]*s, ny = cy + DY[d]*s;
        if (!inBounds(nx, ny)) continue;
        if (b[nx][ny] == player)     ++mine;
        else if (b[nx][ny] == opp)   ++omine;
        else                          ++empty;
    }
    (void)empty;

    // crude pattern table
    if (mine >= 5) return 1'000'000;
    if (mine == 4 && omine == 0) return  50'000;
    if (mine == 3 && omine == 0) return   5'000;
    if (mine == 2 && omine == 0) return     500;
    if (mine == 1 && omine == 0) return      50;
    return 0;
}

int evaluate(const Board& b) {
    int score = 0;
    for (int x = 0; x < N; ++x)
        for (int y = 0; y < N; ++y)
            for (int d = 0; d < 4; ++d) {
                score += scorePattern(b, x, y, d, BLACK);
                score -= scorePattern(b, x, y, d, WHITE);
            }
    return score;
}

// ─── Candidate Moves ──────────────────────────────────────────────────────────
//
// Only consider cells within `radius` of existing stones (huge speedup).

struct Move { int x, y, score; };

std::vector<Move> candidates(const Board& b, int currentPlayer) {
    static constexpr int RADIUS = 2;
    std::array<std::array<bool, N>, N> near{};

    bool anyStone = false;
    for (int x = 0; x < N; ++x)
        for (int y = 0; y < N; ++y)
            if (b[x][y] != EMPTY) {
                anyStone = true;
                for (int dx = -RADIUS; dx <= RADIUS; ++dx)
                    for (int dy = -RADIUS; dy <= RADIUS; ++dy) {
                        int nx = x+dx, ny = y+dy;
                        if (inBounds(nx, ny)) near[nx][ny] = true;
                    }
            }

    std::vector<Move> moves;
    if (!anyStone) {
        // first move: centre
        moves.push_back({N/2, N/2, 0});
        return moves;
    }

    // Quick heuristic score for move ordering (killer moves first → better pruning)
    auto quickScore = [&](int x, int y) -> int {
        Board tmp = b;
        tmp[x][y] = currentPlayer;
        return (currentPlayer == BLACK) ? evaluate(tmp) : -evaluate(tmp);
    };

    for (int x = 0; x < N; ++x)
        for (int y = 0; y < N; ++y)
            if (near[x][y] && b[x][y] == EMPTY)
                moves.push_back({x, y, quickScore(x, y)});

    std::sort(moves.begin(), moves.end(),
              [](const Move& a, const Move& b){ return a.score > b.score; });

    return moves;
}

// ─── Minimax with Alpha-Beta ───────────────────────────────────────────────────

int minimax(Board& b, int depth, int alpha, int beta, bool maximising) {
    // Terminal checks
    if (isWin(b, BLACK)) return  WIN_SCORE + depth;   // prefer quicker wins
    if (isWin(b, WHITE)) return -WIN_SCORE - depth;

    if (depth == 0) return evaluate(b);

    int player = maximising ? BLACK : WHITE;
    auto moves = candidates(b, player);

    if (moves.empty()) return evaluate(b);   // draw / full board

    if (maximising) {
        int best = -INF;
        for (auto& m : moves) {
            b[m.x][m.y] = BLACK;
            int val = minimax(b, depth-1, alpha, beta, false);
            b[m.x][m.y] = EMPTY;
            best  = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;   // β cut-off
        }
        return best;
    } else {
        int best = INF;
        for (auto& m : moves) {
            b[m.x][m.y] = WHITE;
            int val = minimax(b, depth-1, alpha, beta, true);
            b[m.x][m.y] = EMPTY;
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;   // α cut-off
        }
        return best;
    }
}

// ─── AI Move Selection ────────────────────────────────────────────────────────

static constexpr int SEARCH_DEPTH = 4;  // increase for stronger play (slower)

std::pair<int,int> bestMove(Board& b) {
    auto moves = candidates(b, BLACK);
    assert(!moves.empty());

    int  bestVal = -INF;
    std::pair<int,int> bestPos = {moves[0].x, moves[0].y};

    for (auto& m : moves) {
        b[m.x][m.y] = BLACK;
        int val = minimax(b, SEARCH_DEPTH - 1, -INF, INF, false);
        b[m.x][m.y] = EMPTY;
        if (val > bestVal) {
            bestVal = val;
            bestPos = {m.x, m.y};
        }
    }
    return bestPos;
}

// ─── UI ───────────────────────────────────────────────────────────────────────

void printBoard(const Board& b) {
    std::cout << "   ";
    for (int y = 0; y < N; ++y)
        std::cout << (char)('A'+y) << ' ';
    std::cout << '\n';

    for (int x = 0; x < N; ++x) {
        std::cout << (x+1 < 10 ? " " : "") << (x+1) << ' ';
        for (int y = 0; y < N; ++y) {
            if      (b[x][y] == BLACK) std::cout << "X ";
            else if (b[x][y] == WHITE) std::cout << "O ";
            else                       std::cout << ". ";
        }
        std::cout << '\n';
    }
}

int main() {
    Board board{};   // zero-initialised → all EMPTY

    std::cout << "Gomoku  —  You are O (WHITE), AI is X (BLACK)\n"
              << "Enter moves as e.g.  H8  (column letter + row number)\n\n";

    while (true) {
        // ── AI move ──────────────────────────────────────────────────────────
        {
            auto t0 = std::chrono::steady_clock::now();
            auto [ax, ay] = bestMove(board);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                          std::chrono::steady_clock::now() - t0).count();

            board[ax][ay] = BLACK;
            std::cout << "AI plays  " << (char)('A'+ay) << (ax+1)
                      << "  (" << ms << " ms)\n\n";
            printBoard(board);

            if (isWin(board, BLACK)) {
                std::cout << "\nAI wins!\n";
                return 0;
            }
        }

        // ── Human move ───────────────────────────────────────────────────────
        while (true) {
            std::cout << "\nYour move: ";
            std::string input;
            if (!(std::cin >> input)) return 0;   // EOF

            if (input.size() < 2) { std::cout << "Invalid. Try again.\n"; continue; }

            int col = toupper(input[0]) - 'A';
            int row;
            try { row = std::stoi(input.substr(1)) - 1; }
            catch (...) { std::cout << "Invalid. Try again.\n"; continue; }

            if (!inBounds(row, col)) { std::cout << "Out of bounds.\n"; continue; }
            if (board[row][col] != EMPTY) { std::cout << "Cell taken.\n"; continue; }

            board[row][col] = WHITE;
            std::cout << '\n';
            printBoard(board);

            if (isWin(board, WHITE)) {
                std::cout << "\nYou win!\n";
                return 0;
            }
            break;
        }
    }
}