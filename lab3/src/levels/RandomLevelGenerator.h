#pragma once
#include <stdexcept>
#include "levels/BoardGenerator.h"
#include "levels/Difficulty.h"
#include "levels/GameMode.h"
#include "levels/LevelData.h"

template <int LevelCount>
class RandomLevelGenerator {
private:
	static_assert(LevelCount > 0, "LevelCount must be positive");
	BoardGenerator generator;

public:
	GameMode getMode() const { return GameMode::Random; }
	int getTotalLevels() const { return LevelCount; }
	bool hasLevel(int levelNumber) const { return levelNumber >= 1 && levelNumber <= LevelCount; }

	LevelData generate(int levelNumber, Difficulty difficulty) {
		if (!hasLevel(levelNumber)) throw std::out_of_range("Random level index out of range");
		return generator.generateLevel(levelNumber, difficulty);
	}
};
