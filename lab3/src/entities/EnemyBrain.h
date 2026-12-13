#pragma once
#include <random>
#include "entities/GameBoard.h"
#include "logging/ILogger.h"
#include "entities/Robot.h"

class EnemyBrain {
private:
	static constexpr int teleportAttempts = 5;
	std::mt19937 generator{std::random_device{}()};

	void healWhileHurt(Robot& robot, GameBoard& board, ILogger* logger);
	void teleportRandomly(Robot& robot, GameBoard& board, ILogger* logger);

public:
	void useAbilities(Robot& robot, GameBoard& board, ILogger* logger = nullptr);
};
