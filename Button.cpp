#include "Button.hpp"

Button::Button() {}

void Button::init(sf::Font& f,
                   sf::Vector2f position,
                   sf::Vector2f size,
                   const std::string& label,
                   std::function<void()> callback)
{
    font = &f;
    onClick = callback;

    shape.setPosition(position);
    shape.setSize(size);
    shape.setFillColor(sf::Color(80, 80, 80));

    text.setFont(*font);
    text.setString(label);
    text.setCharacterSize(18);
    text.setFillColor(sf::Color::White);

    text.setPosition(
        position.x + 10,
        position.y + 10
    );
}

void Button::draw(sf::RenderWindow& window) {
    window.draw(shape);
    window.draw(text);
}

void Button::handleEvent(sf::Vector2i mousePos, bool clicked) {
    if (shape.getGlobalBounds().contains(mousePos.x, mousePos.y)) {
        shape.setFillColor(sf::Color(120, 120, 120));

        if (clicked && onClick)
            onClick();
    } else {
        shape.setFillColor(sf::Color(80, 80, 80));
    }
}