#include "abilities/AreaStrike.h"
#include <memory>
#include "entities/GameBoard.h"
#include "statuses/OverloadStatus.h"
#include "entities/Robot.h"

bool AreaStrike::canUse(const Robot&, const GameBoard&, int, int) const { return true; }

void AreaStrike::use(Robot& user, GameBoard& board, int, int) {
	for (Robot* robot : board.getRobots()) {
		bool isNear = board.getDistance(user.getCoordH(), user.getCoordW(), robot->getCoordH(), robot->getCoordW()) <= radius;
		if (robot == &user || !isNear) continue;
		robot->takeDamage(damage);
		robot->addStatus(std::make_unique<OverloadStatus>());
	}
}
