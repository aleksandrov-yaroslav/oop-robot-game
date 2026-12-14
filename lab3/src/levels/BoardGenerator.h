#pragma once
#include <array>
#include <cstddef>
#include <random>
#include "levels/Difficulty.h"
#include "entities/EnemyCreator.h"
#include "entities/GameBoard.h"
#include "levels/LevelData.h"

class BoardGenerator {
private:
	static constexpr int baseNoStatusChance = 60;
	static constexpr int baseOneStatusChance = 30;
	static constexpr std::array<StatusType, 5> cellStatusTypes = {
		StatusType::Slow, StatusType::Overload, StatusType::Burning, StatusType::Shield, StatusType::ItemPickup
	};
	std::mt19937 generator{std::random_device{}()};
	EnemyCreator enemyCreator;

	int rollStatusCount(int levelNumber);
	void addRandomStatuses(Playpen& cell, int levelNumber);

public:
	GameBoard generate(int minSize, int maxSize, int levelNumber = 1);
	LevelData generateLevel(int levelNumber, Difficulty difficulty);
};
