#include "Game.hpp"

Game::Game()
    : currentPlayer(Board::BLACK),
      state(PLAYING),
      mode(PVP),
      openingRule(STANDARD),
      winner(Board::EMPTY),
      moveCount(0),
      swapUsedAt3(false),
      swapUsedAt5(false)
{}

bool Game::isMoveAllowedByOpeningRule(int x, int y) const {
    if (openingRule != PRO)
        return true;

    const int center = Board::SIZE / 2;

    if (moveCount == 0)
        return x == center && y == center;

    if (moveCount == 2 && currentPlayer == Board::BLACK) {
        const int dx = x - center;
        const int dy = y - center;
        if (dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2)
            return false;
    }

    return true;
}

bool Game::playMove(int x, int y) {
    if (x < 0 || y < 0 || x >= Board::SIZE || y >= Board::SIZE)
        return false;
    if (state == FINISHED)
        return false;

    if (board.isDoubleThreeForbidden(x, y, currentPlayer))
        return false;

    if (!isMoveAllowedByOpeningRule(x, y))
        return false;

    if (!board.placeMove(x, y, currentPlayer))
        return false;

    moveCount++;

    const int capturedNow = board.performCapture(x, y, currentPlayer);
    board.addCapture(currentPlayer, capturedNow);

    if (board.getCapture(currentPlayer) >= 10) {
        state = FINISHED;
        winner = currentPlayer;
        return true;
    }

    if (board.checkWin(x, y, currentPlayer)) {
        const Board::Cell opp = (currentPlayer == Board::BLACK) ? Board::WHITE : Board::BLACK;
        const bool breakable = board.canBreakFiveByCapture(x, y, currentPlayer);

        if (!breakable) {
            state = FINISHED;
            winner = currentPlayer;
        } else if (board.getCapture(opp) >= 8) {
            state = FINISHED;
            winner = opp;
        } else {
            switchPlayer();
        }
    } else {
        switchPlayer();
    }

    return true;
}

Board::Cell Game::getWinner() const {
    return winner;
}

void Game::switchPlayer() {
    currentPlayer = (currentPlayer == Board::BLACK)
        ? Board::WHITE : Board::BLACK;
}

const Board& Game::getBoard() const {
    return  board;
}

Board::Cell Game::getCurrentPlayer() const {
    return currentPlayer;
}

Game::State Game::getState() const {
    return state;
}

Game::OpeningRule Game::getOpeningRule() const {
    return openingRule;
}

void Game::cycleOpeningRule() {
    if (!canChangeOpeningRule())
        return;

    switch (openingRule) {
        case STANDARD:
            openingRule = PRO;
            break;
        case PRO:
            openingRule = SWAP;
            break;
        case SWAP:
            openingRule = SWAP2;
            break;
        case SWAP2:
            openingRule = STANDARD;
            break;
    }
}

bool Game::canChangeOpeningRule() const {
    return moveCount == 0 && state == PLAYING;
}

bool Game::canUseSwapAction() const {
    if (state != PLAYING)
        return false;
    if (mode != PVP)
        return false;
    if (openingRule == SWAP)
        return moveCount == 3 && !swapUsedAt3;
    if (openingRule == SWAP2) {
        if (moveCount == 3 && !swapUsedAt3)
            return true;
        if (moveCount == 5 && !swapUsedAt5)
            return true;
    }
    return false;
}

bool Game::useSwapAction() {
    if (!canUseSwapAction())
        return false;

    board.swapColors();
    currentPlayer = (currentPlayer == Board::BLACK) ? Board::WHITE : Board::BLACK;

    if (moveCount == 3)
        swapUsedAt3 = true;
    if (openingRule == SWAP2 && moveCount == 5)
        swapUsedAt5 = true;

    return true;
}

int Game::getMoveCount() const {
    return moveCount;
}

void Game::reset() {
    board = Board();                 // reset grid
    currentPlayer = Board::BLACK;    // start player
    state = PLAYING;
    winner = Board::EMPTY;
    moveCount = 0;
    swapUsedAt3 = false;
    swapUsedAt5 = false;
}

void Game::toggleMode() {
    mode = (mode == PVP) ? PVAI : PVP;
}

Game::Mode Game::getMode() const {
    return mode;
}