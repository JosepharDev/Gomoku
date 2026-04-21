#include "GameRender.hpp"

GameRenderer::GameRenderer(sf::RenderWindow& win,
                           const Game& g,
                           std::function<void()> restart,
                           std::function<void()> toggleMode,
                           std::function<void()> suggestMove)
    : window(win), game(g),
      onRestart(restart),
      onToggleMode(toggleMode),
      onSuggestMove(suggestMove)
{
    cellSize = 800.0f / (Board::SIZE - 1);
    fontLoaded = font.loadFromFile("assets/font.ttf");

    restartBtn.init(font,
        {900, 50}, {160, 40},
        "Restart",
        [&]() { if (onRestart) onRestart(); }
    );

    suggestBtn.init(font,
        {900, 110}, {160, 40},
        "Suggest Move",
        [&]() { if (onSuggestMove) onSuggestMove(); }
    );

    modeBtn.init(font,
        {900, 170}, {160, 40},
        "PvP / PvAI",
        [&]() { if (onToggleMode) onToggleMode(); }
    );
}

void GameRenderer::drawBoard() {
    float boardSize = 800.0f;
    float offsetX = 50.0f;
    float offsetY = 50.0f;

    for (int i = 0; i < Board::SIZE; i++) {
        float pos = i * cellSize;

        // vertical lines
        sf::Vertex vLine[] = {
            sf::Vertex(sf::Vector2f(offsetX + pos, offsetY), sf::Color::Black),
            sf::Vertex(sf::Vector2f(offsetX + pos, offsetY + boardSize), sf::Color::Black)
        };

        // horizontal lines
        sf::Vertex hLine[] = {
            sf::Vertex(sf::Vector2f(offsetX, offsetY + pos), sf::Color::Black),
            sf::Vertex(sf::Vector2f(offsetX + boardSize, offsetY + pos), sf::Color::Black)
        };

        window.draw(vLine, 2, sf::Lines);
        window.draw(hLine, 2, sf::Lines);
    }
}

void GameRenderer::drawStones() {
    const Board& board = game.getBoard();
    const float OFFSET = 50.0f;
    for (int x = 0; x < Board::SIZE; x++) {
        for (int y = 0; y < Board::SIZE; y++) {
            auto cell = board.getCell(x, y);

            if (cell == Board::EMPTY)
                continue;

            sf::CircleShape stone(cellSize / 2 - 2);
            stone.setPosition(OFFSET + x * cellSize - stone.getRadius(), OFFSET + y * cellSize - stone.getRadius());

            if (cell == Board::BLACK)
                stone.setFillColor(sf::Color::Black);
            else
                stone.setFillColor(sf::Color::White);

            window.draw(stone);
        }
    }
}

std::pair<int,int> GameRenderer::screenToGrid(sf::Vector2i mousePos) {
    int x = std::round((mousePos.x - 50.0f) / cellSize);
    int y = std::round((mousePos.y - 50.0f) / cellSize);

    if (x < 0 || y < 0 || x >= Board::SIZE || y >= Board::SIZE)
        return {-1, -1};

    return {x, y};
}

void GameRenderer::drawGameOver() {
    if (game.getState() != Game::FINISHED)
        return;

    sf::Vector2u size = window.getSize();

    sf::RectangleShape overlay(sf::Vector2f(size.x, size.y));
    overlay.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(overlay);

    if (!fontLoaded)
        return;

    sf::Text text;
    text.setFont(font);

    std::string msg;

    if (game.getWinner() == Board::BLACK)
        msg = "Black Wins!";
    else if (game.getWinner() == Board::WHITE)
        msg = "White Wins!";
    else
        msg = "Game Over";

    text.setString(msg);
    text.setCharacterSize(50);
    text.setFillColor(sf::Color::White);
    text.setPosition(200, 350);

    window.draw(text);
}
void GameRenderer::handleUI(sf::Vector2i mousePos, bool clicked) {
    restartBtn.handleEvent(mousePos, clicked);
    suggestBtn.handleEvent(mousePos, clicked);
    modeBtn.handleEvent(mousePos, clicked);
}
void GameRenderer::drawUI() {
    restartBtn.draw(window);
    suggestBtn.draw(window);
    modeBtn.draw(window);
}