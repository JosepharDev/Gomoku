#pragma once
#include <array>
#include <cstdint>
#include <vector>

enum Cell : int8_t {
    EMPTY = 0,
    BLACK = 1,
    WHITE = -1,
};

inline Cell opponent(Cell p) {return (p == BLACK) ? WHITE : BLACK;}

struct Move {
    int row, col;
};

class Board {
    public:
        static constexpr int SIZE = 19;
        Board();
        Cell get(int row, int col) const;
        void set(int row, int col, Cell c);
        bool inBounds(int row, int col) const;
        bool isEmpty(int row, int col) const;

        int getCaptures(Cell player) const;
        void addCaptures(Cell player, int n);

        int idx(int row, int col) const {return row * SIZE + col;}

        std::vector<Move> getCandidateMoves(Cell currentPlayer) const;

        Board clone() const;

        const std::array<int8_t, SIZE * SIZE> & raw() const {return cells_;}
    
    private:
    std::array<int8_t, SIZE * SIZE> cells_;
    int blackCaptures_;
    int whiteCaptures_;
};