#pragma once
#include <memory>
#include <random>
#include "entities/Robot.h"

class EnemyCreator {
private:
	std::mt19937 generator{std::random_device{}()};

public:
	std::unique_ptr<Robot> create(int h, int w, int targetRank = 1);
};
