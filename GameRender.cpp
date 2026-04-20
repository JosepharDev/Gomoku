#include "GameRender.hpp"

GameRenderer::GameRenderer(sf::RenderWindow& win, const Game& g)
    : window(win), game(g)
{
    cellSize = 800.0f / (Board::SIZE - 1);
    fontLoaded = font.loadFromFile("assets/font.ttf");
    restartBtn.init(font,
        {820, 50}, {160, 40},
        "Restart",
        [&]() {
            // simple restart (temporary)
            const_cast<Game&>(game) = Game();
        }
    );
    suggestBtn.init(font,
        {820, 110}, {160, 40},
        "Suggest Move",
        [&]() {
            // later AI hook
        }
    );

    modeBtn.init(font,
        {820, 170}, {160, 40},
        "PvP / PvAI",
        [&]() {
            // later mode switch
        }
    );
}

void GameRenderer::drawBoard() {
    float boardSize = 800.0f;

    for (int i = 0; i < Board::SIZE; i++) {
        float pos = i * cellSize;

        sf::Vertex vLine[] = {
            sf::Vertex(sf::Vector2f(pos, 0), sf::Color::Black),
            sf::Vertex(sf::Vector2f(pos, boardSize), sf::Color::Black)
        };

        sf::Vertex hLine[] = {
            sf::Vertex(sf::Vector2f(0, pos), sf::Color::Black),
            sf::Vertex(sf::Vector2f(boardSize, pos), sf::Color::Black)
        };

        window.draw(vLine, 2, sf::Lines);
        window.draw(hLine, 2, sf::Lines);
    }
}

void GameRenderer::drawStones() {
    const Board& board = game.getBoard();

    for (int x = 0; x < Board::SIZE; x++) {
        for (int y = 0; y < Board::SIZE; y++) {
            auto cell = board.getCell(x, y);

            if (cell == Board::EMPTY)
                continue;

            sf::CircleShape stone(cellSize / 2 - 2);
            stone.setPosition(x * cellSize - stone.getRadius(), y * cellSize - stone.getRadius());

            if (cell == Board::BLACK)
                stone.setFillColor(sf::Color::Black);
            else
                stone.setFillColor(sf::Color::White);

            window.draw(stone);
        }
    }
}

std::pair<int,int> GameRenderer::screenToGrid(sf::Vector2i mousePos) {
    int x = std::round(mousePos.x / cellSize);
    int y = std::round(mousePos.y / cellSize);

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