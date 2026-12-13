#include "abilities/RangedStrike.h"
#include <memory>
#include "statuses/BurningStatus.h"
#include "entities/GameBoard.h"
#include "entities/Robot.h"

bool RangedStrike::canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const {
	if (!board.isInside(targetH, targetW)) return false;
	if (board.getDistance(user.getCoordH(), user.getCoordW(), targetH, targetW) > range) return false;
	Robot* target = board.getRobotAt(targetH, targetW);
	return target != nullptr && target != &user;
}

void RangedStrike::use(Robot&, GameBoard& board, int targetH, int targetW) {
	Robot* target = board.getRobotAt(targetH, targetW);
	target->takeDamage(damage);
	target->addStatus(std::make_unique<BurningStatus>(burnTurns));
}
