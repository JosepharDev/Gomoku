#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class Button {
private:
    sf::RectangleShape shape;
    sf::Text text;
    sf::Font* font;

    std::function<void()> onClick;

public:
    Button();

    void init(sf::Font& font,
              sf::Vector2f position,
              sf::Vector2f size,
              const std::string& label,
              std::function<void()> callback);

    void draw(sf::RenderWindow& window);

    void handleEvent(sf::Vector2i mousePos, bool clicked);
};