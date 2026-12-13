#pragma once
#include "levels/BoardGenerator.h"
#include "levels/Difficulty.h"
#include "levels/GameMode.h"
#include "levels/LevelData.h"

class EndlessLevelGenerator {
private:
	BoardGenerator generator;

public:
	GameMode getMode() const;
	int getTotalLevels() const;
	bool hasLevel(int levelNumber) const;
	LevelData generate(int levelNumber, Difficulty difficulty);
};
