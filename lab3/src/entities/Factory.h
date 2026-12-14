#pragma once
#include <random>
#include "entities/EnemyCreator.h"
#include "entities/GameBoard.h"
#include "logging/ILogger.h"

class Factory {
private:
	int startH;
	int startW;
	int spawnRate;
	int timer;
	int enemyRank;
	EnemyCreator enemyCreator;
	std::mt19937 generator{std::random_device{}()};

public:
	Factory(int h, int w, int rate, int spawnRank = 1);
	void tick(GameBoard& gb, ILogger* logger = nullptr);

	int getStartH() const;
	int getStartW() const;
	int getSpawnRate() const;
	int getTimer() const;
	void setTimer(int newTimer);
	int getEnemyRank() const;
};
