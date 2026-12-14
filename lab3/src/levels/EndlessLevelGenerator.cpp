#include "levels/EndlessLevelGenerator.h"
#include <stdexcept>

GameMode EndlessLevelGenerator::getMode() const { return GameMode::Endless; }
int EndlessLevelGenerator::getTotalLevels() const { return 0; }
bool EndlessLevelGenerator::hasLevel(int levelNumber) const { return levelNumber >= 1; }

LevelData EndlessLevelGenerator::generate(int levelNumber, Difficulty difficulty) {
	if (levelNumber < 1) throw std::out_of_range("Level number must be positive");
	return generator.generateLevel(levelNumber, difficulty);
}
