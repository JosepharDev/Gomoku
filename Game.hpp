#pragma once
#include "Board.hpp"

class Game {
    public:
        enum State {
            PLAYING,
            FINISHED
        };
        Game();
        bool playMove(int x, int y);
        void switchPlayer();
        const Board& getBoard() const;
        Board::Cell getCurrentPlayer() const;
        State getState() const;
        Board::Cell getWinner() const;
    private:
        Board board;
        Board::Cell currentPlayer;
        State state;
        Board::Cell winner;
};