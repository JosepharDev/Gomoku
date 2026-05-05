#pragma once
#include <SFML/Graphics.hpp>
#include "Game.hpp"
#include "Button.hpp"
#include <functional>
#include <cmath>

class GameRenderer {
private:
    sf::RenderWindow& window;
    const Game& game;

    float cellSize;
    sf::Font font;
    bool fontLoaded;

    Button restartBtn;
    Button suggestBtn;
    Button modeBtn;
    Button openingRuleBtn;
    Button swapActionBtn;

    // ✅ callbacks belong here
    std::function<void()> onRestart;
    std::function<void()> onToggleMode;
    std::function<void()> onSuggestMove;
    std::function<void()> onCycleOpeningRule;
    std::function<void()> onSwapAction;

public:
    GameRenderer(sf::RenderWindow& win,
                 const Game& g,
                 std::function<void()> restart,
                 std::function<void()> toggleMode,
                 std::function<void()> suggestMove,
                 std::function<void()> cycleOpeningRule,
                 std::function<void()> swapAction);

    void drawBoard();
    void drawStones();
    void drawGameOver();

    std::pair<int,int> screenToGrid(sf::Vector2i mousePos);

    void drawUI();
    void handleUI(sf::Vector2i mousePos, bool clicked);
};