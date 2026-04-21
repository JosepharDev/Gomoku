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

    // ✅ callbacks belong here
    std::function<void()> onRestart;
    std::function<void()> onToggleMode;
    std::function<void()> onSuggestMove;

public:
    GameRenderer(sf::RenderWindow& win,
                 const Game& g,
                 std::function<void()> restart,
                 std::function<void()> toggleMode,
                 std::function<void()> suggestMove);

    void drawBoard();
    void drawStones();
    void drawGameOver();

    std::pair<int,int> screenToGrid(sf::Vector2i mousePos);

    void drawUI();
    void handleUI(sf::Vector2i mousePos, bool clicked);
};