// GUI.hpp
#pragma once
#include <SFML/Graphics.hpp>
#include "Board.hpp"
#include "AI.hpp"
#include "Rules.hpp"

class GUI {
public:
    GUI();
    void run();

private:
    void render();
    void handleClick(int pixelX, int pixelY);
    void resetGame();
    sf::Vector2i pixelToCell(int x, int y);

    sf::RenderWindow window_;
    Board            board_;
    AI               ai_;
    Cell             currentPlayer_;
    Cell             humanPlayer_;
    bool             vsAiMode_;
    bool             gameOver_;
    Cell             winner_;
    double           aiTimeMs_;
    sf::Font         font_;
    bool             fontLoaded_;

    // Visual constants
    static constexpr int CELL_SIZE   = 40;
    static constexpr int MARGIN      = 40;
    static constexpr int STONE_RADIUS = 17;
};