#pragma once
#include "Board.hpp"

class Game {
public:
    enum State {
        PLAYING,
        FINISHED
    };

    enum Mode {
        PVP,
        PVAI
    };

    Game();

    bool playMove(int x, int y);
    void switchPlayer();

    const Board& getBoard() const;

    Board::Cell getCurrentPlayer() const;
    Board::Cell getWinner() const;

    State getState() const;
    Mode getMode() const;

    void toggleMode();
    void reset();

private:
    Board board;
    Board::Cell currentPlayer;
    State state;
    Mode mode;
    Board::Cell winner;
};