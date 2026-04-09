// GUI.cpp (key parts)
#include "GUI.hpp"
// ...existing code...
GUI::GUI()
    : window_(
          sf::VideoMode(sf::Vector2u{
              static_cast<unsigned>(Board::SIZE * CELL_SIZE + 2 * MARGIN + 200),
              static_cast<unsigned>(Board::SIZE * CELL_SIZE + 2 * MARGIN)}),
          "Gomoku AI"),
    ai_(3),
      currentPlayer_(BLACK),
      humanPlayer_(BLACK),
            vsAiMode_(false),
      gameOver_(false),
      winner_(EMPTY),
            aiTimeMs_(0.0),
            fontLoaded_(false)
{
    window_.setFramerateLimit(60);
        fontLoaded_ = font_.openFromFile("assets/font.ttf");
}

void GUI::run() {
    while (window_.isOpen()) {
        bool humanMoved = false;

        while (const std::optional event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window_.close();
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (gameOver_ && key->code == sf::Keyboard::Key::R) {
                    resetGame();
                    continue;
                }
                if (key->code == sf::Keyboard::Key::V) {
                    vsAiMode_ = !vsAiMode_;
                    resetGame();
                    continue;
                }
                if (key->code == sf::Keyboard::Key::Escape) {
                    window_.close();
                }
            }

            if (!gameOver_ && (!vsAiMode_ || currentPlayer_ == humanPlayer_)) {
                if (const auto* mb = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mb->button == sf::Mouse::Button::Left) {
                        const Cell before = currentPlayer_;
                        handleClick(mb->position.x, mb->position.y);
                        humanMoved = (before != currentPlayer_);
                    }
                }
            }
        }

        if (humanMoved) {
            render();
        }

        if (!gameOver_) {
            if (Rules::isWin(board_, BLACK)) {
                gameOver_ = true;
                winner_ = BLACK;
            } else if (Rules::isWin(board_, WHITE)) {
                gameOver_ = true;
                winner_ = WHITE;
            }
        }

        if (gameOver_) {
            render();
            continue;
        }

        // AI turn
        if (vsAiMode_ && currentPlayer_ != humanPlayer_) {
            Move m = ai_.findBestMove(board_, currentPlayer_);
            aiTimeMs_ = ai_.lastSearchTimeMs();
            if (m.row == -1 || m.col == -1) {
                gameOver_ = true;
                winner_ = EMPTY;
            } else {
                Rules::applyMove(board_, m.row, m.col, currentPlayer_);
                if (Rules::isWin(board_, currentPlayer_)) {
                    gameOver_ = true;
                    winner_ = currentPlayer_;
                }
                currentPlayer_ = opponent(currentPlayer_);
            }
        }

        render();
    }
}

// ...existing code...

void GUI::render() {
    window_.clear(sf::Color(220, 179, 92));  // wood color

    // Draw grid
    sf::RectangleShape line;
    line.setFillColor(sf::Color::Black);
    for (int i = 0; i < Board::SIZE; ++i) {
        // Horizontal
        line.setSize({(float)(Board::SIZE - 1) * CELL_SIZE, 1.f});
        line.setPosition({(float)MARGIN, (float)(MARGIN + i * CELL_SIZE)});
        window_.draw(line);
        // Vertical
        line.setSize({1.f, (float)(Board::SIZE - 1) * CELL_SIZE});
        line.setPosition({(float)(MARGIN + i * CELL_SIZE), (float)MARGIN});
        window_.draw(line);
    }

    // Draw stones
    sf::CircleShape stone(STONE_RADIUS);
    stone.setOrigin({(float)STONE_RADIUS, (float)STONE_RADIUS});
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            Cell cell = board_.get(r, c);
            if (cell == EMPTY) continue;
            stone.setFillColor(cell == BLACK ? sf::Color::Black : sf::Color::White);
            stone.setPosition({(float)(MARGIN + c * CELL_SIZE),
                               (float)(MARGIN + r * CELL_SIZE)});
            window_.draw(stone);
        }
    }

    if (fontLoaded_) {
        sf::Text timerText(font_, "", 16);
        timerText.setFillColor(sf::Color::Black);
        timerText.setString(vsAiMode_
                                ? "Mode: Vs AI\nAI Time: " + std::to_string((int)aiTimeMs_) + " ms"
                                : "Mode: Player vs Player");
        timerText.setPosition({(float)(Board::SIZE * CELL_SIZE + MARGIN + 10), 20.f});
        window_.draw(timerText);

        sf::Text capText(font_, "", 14);
        capText.setFillColor(sf::Color::Black);
        capText.setString(
            "Black caps: " + std::to_string(board_.getCaptures(BLACK)) + "\n"
            "White caps: " + std::to_string(board_.getCaptures(WHITE))
        );
        capText.setPosition({(float)(Board::SIZE * CELL_SIZE + MARGIN + 10), 60.f});
        window_.draw(capText);

        if (gameOver_) {
            sf::RectangleShape panel;
            panel.setSize({(float)(Board::SIZE * CELL_SIZE - 40), 120.f});
            panel.setFillColor(sf::Color(245, 245, 245, 235));
            panel.setOutlineColor(sf::Color::Black);
            panel.setOutlineThickness(2.f);
            panel.setPosition({(float)(MARGIN + 20), (float)(MARGIN + Board::SIZE * CELL_SIZE / 2 - 70)});
            window_.draw(panel);

            std::string winnerText = "Draw";
            if (winner_ == BLACK) winnerText = "Black wins";
            if (winner_ == WHITE) winnerText = "White wins";

            sf::Text gameOverText(font_, "Game Over: " + winnerText, 26);
            gameOverText.setFillColor(sf::Color::Black);
            gameOverText.setPosition({(float)(MARGIN + 40), (float)(MARGIN + Board::SIZE * CELL_SIZE / 2 - 45)});
            window_.draw(gameOverText);

            sf::Text restartText(font_, "Press R to restart  |  V toggle mode  |  Esc quit", 18);
            restartText.setFillColor(sf::Color::Black);
            restartText.setPosition({(float)(MARGIN + 40), (float)(MARGIN + Board::SIZE * CELL_SIZE / 2)});
            window_.draw(restartText);
        }
    }

    window_.display();
}
void GUI::handleClick(int x, int y) {
    int col = (x - MARGIN + CELL_SIZE / 2) / CELL_SIZE;
    int row = (y - MARGIN + CELL_SIZE / 2) / CELL_SIZE;

    if (!board_.inBounds(row, col))
        return;
    if (!Rules::isLegalMove(board_, row, col, currentPlayer_))
        return;

    Rules::applyMove(board_, row, col, currentPlayer_);
    if (Rules::isWin(board_, currentPlayer_)) {
        gameOver_ = true;
        winner_ = currentPlayer_;
        return;
    }
    currentPlayer_ = opponent(currentPlayer_);
}

void GUI::resetGame() {
    board_ = Board();
    currentPlayer_ = BLACK;
    humanPlayer_ = BLACK;
    gameOver_ = false;
    winner_ = EMPTY;
    aiTimeMs_ = 0.0;
}