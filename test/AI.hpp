#pragma once
#include "Board.hpp"
#include "Rules.hpp"
#include "Heuristic.hpp"
#include <limits>
#include <chrono>

class AI {
    public:
        explicit AI(int depth = 10);
        
        // returns the best move for player
        Move findBestMove(const Board& board, Cell player);

        // Time taken for last search (ms)
        double lastSearchTimeMs() const {return lastTimeMs_;}

    private:
        int maxDepth_;
        double lastTimeMs_;

        int minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing, Cell aiPlayer);
};