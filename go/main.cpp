#include <SFML/Graphics.hpp>
#include "Game.hpp"
#include "GameRender.hpp"
#include "AI.hpp"

int main() {
    sf::RenderWindow window(sf::VideoMode(1500, 1000), "Gomoku");

    Game game;
    AI ai;

    // 👉 callbacks
    auto restart = [&]() {
        game.reset();
    };

    auto toggleMode = [&]() {
        game.toggleMode();
    };

    auto suggestMove = [&]() {
        if (game.getState() != Game::PLAYING)
            return;

        auto [sx, sy] = ai.findBestMove(
            game.getBoard(),
            game.getCurrentPlayer()
        );

        // suggestion = just play move for now
        game.playMove(sx, sy);
    };

    auto cycleOpeningRule = [&]() {
        game.cycleOpeningRule();
    };

    auto swapAction = [&]() {
        game.useSwapAction();
    };

    GameRenderer renderer(window, game, restart, toggleMode, suggestMove, cycleOpeningRule, swapAction);

    while (window.isOpen()) {
        sf::Event event;

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::MouseButtonPressed) {
                auto mousePos = sf::Mouse::getPosition(window);

                renderer.handleUI(mousePos, true);

                auto [gx, gy] = renderer.screenToGrid(mousePos);

                if (game.getState() == Game::PLAYING) {
                    if (game.playMove(gx, gy)) {

                        // AI move
                        if (game.getMode() == Game::PVAI &&
                            game.getState() == Game::PLAYING) {

                            auto [ax, ay] = ai.findBestMove(
                                game.getBoard(),
                                game.getCurrentPlayer()
                            );

                            game.playMove(ax, ay);
                        }
                    }
                }
            }
        }

        window.clear(sf::Color(200, 170, 120));
        renderer.drawBoard();
        renderer.drawStones();
        renderer.drawGameOver();
        renderer.drawUI();
        window.display();
    }
}