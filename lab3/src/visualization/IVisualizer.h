#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "levels/Difficulty.h"
#include "entities/GameBoard.h"
#include "levels/GameMode.h"
#include "levels/GameModifiers.h"
#include "core/PlayerController.h"
#include "entities/Robot.h"
#include "visualization/ViewMode.h"

class IVisualizer {
public:
	virtual ~IVisualizer() = default;
	virtual void cycleViewMode() = 0;
	virtual ViewMode getViewMode() const = 0;
	virtual std::string getStyleName() const = 0;
	virtual std::string getStyleNotice() const = 0;

	virtual void drawGame(sf::RenderWindow& window,
						  const GameBoard& board,
						  const Robot* player,
						  const PlayerController& controller,
						  int currentLevel,
						  int totalLevels,
						  Difficulty difficulty,
						  const GameModifiers& modifiers) = 0;

	virtual void drawMenu(sf::RenderWindow& window,
						  Difficulty difficulty,
						  const std::string& visualStyleName,
						  const std::string& logSinkName,
						  int logMask,
						  const std::string& statusNotice) = 0;

	virtual void drawEndScreen(sf::RenderWindow& window, bool isWin, int reachedLevel) = 0;
};
