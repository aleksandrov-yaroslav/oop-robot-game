#pragma once
#include <memory>
#include <vector>
#include "levels/Difficulty.h"
#include "entities/Factory.h"
#include "entities/GameBoard.h"
#include "levels/GameMode.h"
#include "levels/GameModifiers.h"

class GameSnapshot {
public:
	GameMode mode = GameMode::Random;
	int currentLevel = 1;
	int totalLevels = 3;
	Difficulty difficulty = Difficulty::Normal;
	GameModifiers modifiers;
	bool usedAbilityThisTurn = false;
	int playerIndex = 0;
	GameBoard board;
	std::vector<std::unique_ptr<Factory>> factories;
};
