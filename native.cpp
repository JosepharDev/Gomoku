#include <vector>
#include <iostream>

const int BOARD_SIZE = 19
const int EMPTY = 0
const int PLAYER = 1 // minimizer
const int AI = 2 = // maximizer

struct Move {
    int r, c;
};

int board[BOARD_SIZE * BOARD_SIZE] = {0}

bool is_bounds(int r, int c)
{
    return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE;
}

// int evaluate_board(int depth, bool is_maximazing)
// {
//     // for now let's pretend this return 100 if ai wins
//     // -100 if player wins
//     // 0 for draw
//     // in game you'd count 3-in-a-row, 4-in-a-row etc..
//     return 0
// }

int minimax(int depth, bool isMaximizing)
{
    //base case : game over, reach limit
    int score = evaluate_board()
    if (depth = 0) return score;

    if (is_maximazing)
    {
        int best_score = -1000000;
        for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++)
        {
            if (board[i] == EMPTY)
            {
                board[i] == AI; // try move
                best_score = std::max(best_score, minimax(depth -1, false));
                board[i] = EMPTY // undo move
            }
        }
        return best_score
    } else
    {
        int best_score = 1000000
        for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++)
        {
            if (board[i] == EMPTY)
            {
                board[i] = PLAYER; //try move
                best_score = std::min(best_score, minimax(depth - 1, true));
                board[i] = EMPTY; // undo move
            }
        }
        return best_score
    }
}

// alpha = the best score the maximizer can currently guarantee
// beta = the best score the minimizer can currently guarantee
int minimax_ab(int depth, int alpha, int beta, bool is_maximazing)
{
    if (depth == 0) return evaluate_board();
    if (is_maximazing)
    {
        int best_score = -1000000;
        for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++)
        {
            if (board[i] == EMPTY)
            {
                board[i] = AI;
                int score = minimax_ab(depth -1, alpha, beta, false);
                board[i] = EMPTY
                best_score = std::max(best_score, score);
                alpha = std::max(alpha, best_score);
                if (beta <= alpha) break; /// prune condition
            }
        }
        return best_score
    } else
    {
        int best_score = 1000000;
        for (int i = 0; i < BOARD_SIZE * BOARD_SIZE; i++)
        {
            if (board[i] == EMPTY)
            {
                board[i] = PLAYER;
                int score = minimax_ab(depth - 1, alpha, beta, true);
                board[i] == EMPTY;
                best_score = std::min(best_score, score);
                beta = std::min(beta, best_score);

                if (beta <= alpha) break; // prune
            } 
        }
        return best_score
    }
}

Move find_best_move()
{
    int best_val = -1000000;
    Move = best_move = {-1, -1};
    for (int r = 0; r < BOARD_SIZE; r++;)
    {
        for (int c = 0; c < BOARD_SIZE; c++;)
        {
            int idx = r*BOARD_SIZE+c;
            if (board[idx] == EMPTY)
            {
                board[idx] = AI;
                int move_val = minimax_ab(4, -1000000, 1000000, false);
                board[idx] = EMPTY;

                if  (move_val > best_val)
                {
                    best_val = move_val;
                    best_move = {r, c};
                }
            }
        }
    }
    return best_move;
}

// check a specific 5-stone window

int score_window(int white_count, int black_count)
{
    //if both players have stones in this window, it's useless for both
    if (white_count > 0 && black_count > 0) return 0;
    if (black_count == 5) return 100000; // ai win
    if (black_count == 4) return 1000;
    if (black_count == 3) return 100;

    if (white_count == 5) return -100000; // Player win
    if (white_count == 4) return -1000;
    if (white_count == 3) return -100;
    return 0;
}

int evaluate_board()
{
    int total_score = 0;
    //scanning horizontally
    for (int r = 0; r < BOARD_SIZE; r++)
    {
        for (int c = 0; r < BOARD_SIZE; c++)
        {
            int black = 0, white = 0;
            for (int i = 0; i < 5; i++)
            {
                if (board[r * BOARD_SIZE + (c + i)] == AI) black++;
                else if (board[r * BOARD_SIZE + (c + i)] == PLAYER) white++;
            }
            total_score += score_window(white, black);
        }
    }
    // repeat vertical , diagonals
    return total_score;
}

