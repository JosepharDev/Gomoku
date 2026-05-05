#include "GameRender.hpp"

GameRenderer::GameRenderer(sf::RenderWindow& win,
                           const Game& g,
                           std::function<void()> restart,
                           std::function<void()> toggleMode,
                   std::function<void()> suggestMove,
                   std::function<void()> cycleOpeningRule,
                   std::function<void()> swapAction)
    : window(win), game(g),
      onRestart(restart),
      onToggleMode(toggleMode),
    onSuggestMove(suggestMove),
    onCycleOpeningRule(cycleOpeningRule),
    onSwapAction(swapAction)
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

    openingRuleBtn.init(font,
        {900, 360}, {250, 40},
        "Opening Rule",
        [&]() { if (onCycleOpeningRule) onCycleOpeningRule(); }
    );

    swapActionBtn.init(font,
        {900, 410}, {250, 40},
        "Use Swap",
        [&]() { if (onSwapAction) onSwapAction(); }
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
    openingRuleBtn.handleEvent(mousePos, clicked);
    if (game.canUseSwapAction())
        swapActionBtn.handleEvent(mousePos, clicked);
}
void GameRenderer::drawUI() {
    restartBtn.draw(window);
    suggestBtn.draw(window);
    modeBtn.draw(window);
    openingRuleBtn.draw(window);
    if (game.canUseSwapAction())
        swapActionBtn.draw(window);

    if (!fontLoaded)
        return;

    const Board& board = game.getBoard();

    sf::Text captureTitle;
    captureTitle.setFont(font);
    captureTitle.setCharacterSize(24);
    captureTitle.setFillColor(sf::Color::Black);
    captureTitle.setString("Captures");
    captureTitle.setPosition(900, 250);
    window.draw(captureTitle);

    sf::Text blackCapture;
    blackCapture.setFont(font);
    blackCapture.setCharacterSize(20);
    blackCapture.setFillColor(sf::Color::Black);
    blackCapture.setString("Black: " + std::to_string(board.getCapture(Board::BLACK)) + " / 10");
    blackCapture.setPosition(900, 285);
    window.draw(blackCapture);

    sf::Text whiteCapture;
    whiteCapture.setFont(font);
    whiteCapture.setCharacterSize(20);
    whiteCapture.setFillColor(sf::Color::Black);
    whiteCapture.setString("White: " + std::to_string(board.getCapture(Board::WHITE)) + " / 10");
    whiteCapture.setPosition(900, 315);
    window.draw(whiteCapture);

    sf::Text openingRule;
    openingRule.setFont(font);
    openingRule.setCharacterSize(20);
    openingRule.setFillColor(sf::Color::Black);
    std::string openingRuleName = "Standard";
    switch (game.getOpeningRule()) {
        case Game::STANDARD:
            openingRuleName = "Standard";
            break;
        case Game::PRO:
            openingRuleName = "Pro";
            break;
        case Game::SWAP:
            openingRuleName = "Swap";
            break;
        case Game::SWAP2:
            openingRuleName = "Swap2";
            break;
    }
    openingRule.setString("Opening: " + openingRuleName);
    openingRule.setPosition(900, 460);
    window.draw(openingRule);

    sf::Text openingHint;
    openingHint.setFont(font);
    openingHint.setCharacterSize(16);
    openingHint.setFillColor(sf::Color::Black);
    std::string hint = "Rule can be changed only before move 1";
    if (game.getOpeningRule() == Game::PRO) {
        if (game.getMoveCount() == 0)
            hint = "Pro: Black must play center on first move";
        else if (game.getMoveCount() == 2)
            hint = "Pro: Black third move must be outside center 5x5";
        else
            hint = "Pro opening constraints completed";
    } else if (game.getOpeningRule() == Game::SWAP || game.getOpeningRule() == Game::SWAP2) {
        if (game.canUseSwapAction())
            hint = "Swap window active: click Use Swap to invert colors";
        else
            hint = "Swap rules enabled (PvP only for swap action)";
    }
    openingHint.setString(hint);
    openingHint.setPosition(900, 490);
    window.draw(openingHint);
}