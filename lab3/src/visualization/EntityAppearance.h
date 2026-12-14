#pragma once
#include <SFML/Graphics.hpp>

class EntityAppearance {
private:
	char symbol;
	sf::Color color;

public:
	EntityAppearance(char glyph = '?', sf::Color tint = sf::Color::White)
		: symbol(glyph), color(tint) {}

	char getSymbol() const { return symbol; }
	const sf::Color& getColor() const { return color; }
};
