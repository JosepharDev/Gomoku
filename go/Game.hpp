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

    enum OpeningRule {
        STANDARD,
        PRO,
        SWAP,
        SWAP2
    };

    Game();

    bool playMove(int x, int y);
    void switchPlayer();

    const Board& getBoard() const;

    Board::Cell getCurrentPlayer() const;
    Board::Cell getWinner() const;

    State getState() const;
    Mode getMode() const;
    OpeningRule getOpeningRule() const;

    void cycleOpeningRule();
    bool canChangeOpeningRule() const;
    bool canUseSwapAction() const;
    bool useSwapAction();
    int getMoveCount() const;

    void toggleMode();
    void reset();

private:
    Board board;
    Board::Cell currentPlayer;
    State state;
    Mode mode;
    OpeningRule openingRule;
    Board::Cell winner;
    int moveCount;
    bool swapUsedAt3;
    bool swapUsedAt5;

    bool isMoveAllowedByOpeningRule(int x, int y) const;
};