#pragma once
#include <functional>
#include <string>
#include <SFML/Graphics.hpp>
#include "entities/GameBoard.h"
#include "logging/ILogger.h"
#include "entities/Robot.h"
#include "visualization/ViewMode.h"

class StandardRenderStyle {
private:
	sf::Texture passCellTex, notPassCellTex, playerTex, enemyTex, allyTex, factoryTex;
	bool texturesLoaded = false;

	void drawCells(sf::RenderWindow& window, const GameBoard& gb, int cellSize);
	void drawRobots(sf::RenderWindow& window, const GameBoard& gb, const Robot* player, int cellSize);
	void drawFactories(sf::RenderWindow& window, const GameBoard& gb, int cellSize);
	void drawHighlights(sf::RenderWindow& window, const GameBoard& gb, ViewMode viewMode, int cellSize);
	void highlightCell(sf::RenderWindow& window, int row, int column, const sf::Color& color, int cellSize);
	void highlightCells(sf::RenderWindow& window, const GameBoard& gb, const sf::Color& color,
						const std::function<bool(const Playpen&)>& isHighlighted, int cellSize);
	void highlightEnemies(sf::RenderWindow& window, const GameBoard& gb, int cellSize);

public:
	explicit StandardRenderStyle(ILogger* logger = nullptr);
	void drawBoard(sf::RenderWindow& window, const GameBoard& gb, const Robot* player,
				   ViewMode viewMode, int cellSize, const sf::Font& font);
	std::string getStyleName() const;
	std::string getNotice() const;
};
