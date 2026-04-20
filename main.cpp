#include <SFML/Graphics.hpp>
#include "Game.hpp"
#include "GameRender.hpp"

int main() {
    sf::RenderWindow window(sf::VideoMode(1200, 800), "Gomoku");

    Game game;
    GameRenderer renderer(window, game);
    while (window.isOpen()) {
        sf::Event event;

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseButtonPressed) {
                auto mousePos = sf::Mouse::getPosition(window);
                renderer.handleUI(mousePos, true);

                auto [x, y] = renderer.screenToGrid(
                    sf::Mouse::getPosition(window)
                );
                if (game.getState() == Game::PLAYING){
                    game.playMove(x, y);
                }
            }
        }


        window.clear(sf::Color(200, 170, 120)); // wood color
        renderer.drawBoard();
        renderer.drawStones();
        renderer.drawGameOver();
        renderer.drawUI();
        window.display();
    }
}