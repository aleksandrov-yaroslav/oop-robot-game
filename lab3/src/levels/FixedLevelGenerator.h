#pragma once
#include <string>
#include <vector>
#include "levels/Difficulty.h"
#include "levels/GameMode.h"
#include "levels/LevelData.h"

class FixedLevelGenerator {
private:
	std::string filePath;
	int totalLevels = 0;
	std::vector<std::string> rawLevelBlocks;

	void loadFile();

public:
	explicit FixedLevelGenerator(const std::string& path = "config/levels.txt");

	GameMode getMode() const;
	int getTotalLevels() const;
	bool hasLevel(int levelNumber) const;
	LevelData generate(int levelNumber, Difficulty difficulty);
};
