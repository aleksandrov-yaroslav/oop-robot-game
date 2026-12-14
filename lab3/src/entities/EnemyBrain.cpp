#include "entities/EnemyBrain.h"

void EnemyBrain::useAbilities(Robot& robot, GameBoard& board, ILogger* logger) {
	healWhileHurt(robot, board, logger);
	teleportRandomly(robot, board, logger);
}

void EnemyBrain::healWhileHurt(Robot& robot, GameBoard& board, ILogger* logger) {
	if (!robot.getAbilities().has(AbilityType::Heal)) return;
	while (robot.getHealth() < robot.getMaxHealth() && robot.useAbility(AbilityType::Heal, board, 0, 0)) {
		if (logger != nullptr) {
			logger->log(LogLevel::GameInfo, "Enemy at (" + std::to_string(robot.getCoordH()) + "," +
						std::to_string(robot.getCoordW()) + ") used Heal");
		}
	}
}

void EnemyBrain::teleportRandomly(Robot& robot, GameBoard& board, ILogger* logger) {
	if (!robot.getAbilities().has(AbilityType::Teleport)) return;
	int range = robot.getAbilities().get(AbilityType::Teleport)->getRange();
	std::uniform_int_distribution<> offset(-range, range);
	for (int attempt = 0; attempt < teleportAttempts; attempt++) {
		int targetH = robot.getCoordH() + offset(generator);
		int targetW = robot.getCoordW() + offset(generator);
		if (robot.useAbility(AbilityType::Teleport, board, targetH, targetW)) {
			if (logger != nullptr) {
				logger->log(LogLevel::GameInfo, "Enemy teleported to (" + std::to_string(targetH) + "," +
							std::to_string(targetW) + ")");
			}
			return;
		}
	}
}
