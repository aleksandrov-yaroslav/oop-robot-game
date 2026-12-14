#include "entities/EnemyCreator.h"

std::unique_ptr<Robot> EnemyCreator::create(int h, int w, int targetRank) {
	std::unique_ptr<Robot> enemy = std::make_unique<Robot>();
	enemy->setAlly(false);
	enemy->setCoordH(h);
	enemy->setCoordW(w);
	enemy->scaleToRank(targetRank);
	std::uniform_int_distribution<> pick(0, 1);
	enemy->getAbilities().learn(pick(generator) == 0 ? AbilityType::Heal : AbilityType::Teleport);
	return enemy;
}
