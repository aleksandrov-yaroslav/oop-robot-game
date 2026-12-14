#pragma once
#include <memory>
#include <vector>
#include "entities/Factory.h"
#include "entities/GameBoard.h"

class LevelData {
public:
	GameBoard board;
	std::vector<std::unique_ptr<Factory>> factories;
	int playerStartH = 1;
	int playerStartW = 1;
};
