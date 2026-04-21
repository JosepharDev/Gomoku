#include "Game.hpp"

Game::Game()
    : currentPlayer(Board::BLACK),
      state(PLAYING),
      mode(PVP),                
      winner(Board::EMPTY)
{}

bool Game::playMove(int x, int y) {
    if (x < 0 || y < 0 || x >= Board::SIZE || y >= Board::SIZE)
        return false;
    if (state == FINISHED)
        return false;

    if (board.isDoubleThreeForbidden(x, y, currentPlayer))
        return false;

    if (!board.placeMove(x, y, currentPlayer))
        return false;

    if (board.checkWin(x, y, currentPlayer)) {
        state = FINISHED;
        winner = currentPlayer;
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

void Game::reset() {
    board = Board();                 // reset grid
    currentPlayer = Board::BLACK;    // start player
    state = PLAYING;
    winner = Board::EMPTY;
}

void Game::toggleMode() {
    mode = (mode == PVP) ? PVAI : PVP;
}

Game::Mode Game::getMode() const {
    return mode;
}