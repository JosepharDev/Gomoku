// Why Minimax + Alpha-Beta?
// Minimax models the game as a tree: you pick the move that maximizes your score, assuming the opponent always picks the move that minimizes it. For 10 levels deep with a 361-cell board, this is astronomical — so we prune branches with Alpha-Beta, which skips subtrees that can't affect the final decision.

#include "AI.hpp"
#include <algorithm>

AI::AI(int depth) : maxDepth_(depth), lastTimeMs_(0.0){}

Move AI::findBestMove(const Board& board, Cell player){
    auto start = std::chrono::high_resolution_clock::now();
    int bestScore = std::numeric_limits<int>::min();
    Move bestMove = {-1, -1};
    auto candidates  = board.getCandidateMoves(player);
    
    // Move ordering: evaluate each candidate shallowly and sort best-first
    // this makes Alpha-Beta prune far more branches
    std::sort(candidates.begin(), candidates.end(), [&](const Move& a, const Move& b) {
        // quick 1-ply heuristic score for ordering
        Board ta = board.clone(); Rules::applyMove(ta, a.row, a.col, player);
        Board tb = board.clone(); Rules::applyMove(tb, b.row, b.col, player);
        return Heuristic::evaluate(ta, player) > Heuristic::evaluate(tb, player);
    });
    int alpha = std::numeric_limits<int>::min();
    int beta = std::numeric_limits<int>::max();
    
    for (const Move& m: candidates){
        if (!Rules::isLegalMove(board, m.row, m.col, player)) continue;

        Board next = board.clone();
        Rules::applyMove(next, m.row, m.col, player);

        int score = minimax(next, maxDepth_ - 1, alpha, beta, false, player);
        if (score > bestScore){
            bestScore = score;
            bestMove = m;
        }
        alpha = std::max(alpha, bestScore);
    }
    auto end = std::chrono::high_resolution_clock::now();
    lastTimeMs_ = std::chrono::duration<double, std::milli>(end - start).count();
    return bestMove;
}

int AI::minimax(Board& board, int depth, int alpha, int beta, bool isMaximizing, Cell aiPlayer){
    
    Cell currentPlayer = isMaximizing ? aiPlayer : opponent(aiPlayer);

    // terminal conditions
    if (Rules::isWin(board, aiPlayer)) return 1'000'000 + depth;
    if (Rules::isWin(board, opponent(aiPlayer))) return -1'000'000 - depth;
    if (depth == 0)
        return Heuristic::evaluate(board, aiPlayer);

    auto candidates = board.getCandidateMoves(currentPlayer);
    if (candidates.empty()) return Heuristic::evaluate(board, aiPlayer);

    if (isMaximizing){
        int best = std::numeric_limits<int>::min();
        for (const Move& m : candidates){
            if (!Rules::isLegalMove(board, m.row, m.col, currentPlayer))
                continue;
            Board next = board.clone();
            Rules::applyMove(next, m.row, m.col, currentPlayer);
            best = std::max(best, minimax(next, depth - 1, alpha, beta, false, aiPlayer));
            alpha = std::max(alpha, best);
            if (beta <= alpha) break; // < beta cutoff (prune!)
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const Move& m : candidates) {
            if (! Rules::isLegalMove(board, m.row, m.col, currentPlayer))
                continue;
            Board next = board.clone();
            Rules::applyMove(next, m.row, m.col, currentPlayer);
            best = std::min(best, minimax(next, depth - 1, alpha, beta, true, aiPlayer));
            beta = std::min(beta, best);
            if (beta <= alpha) break; // < alpha cutoff (prune!)
        }
        return best;
    }
}