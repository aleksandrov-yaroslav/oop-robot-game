#include "abilities/TeleportAbility.h"
#include "entities/GameBoard.h"
#include "entities/Robot.h"

bool TeleportAbility::canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const {
	return board.isInside(targetH, targetW)
		&& board.getDistance(user.getCoordH(), user.getCoordW(), targetH, targetW) <= range
		&& board.board[targetH][targetW]->getPass()
		&& board.getRobotAt(targetH, targetW) == nullptr;
}

void TeleportAbility::use(Robot& user, GameBoard& board, int targetH, int targetW) {
	user.setCoordH(targetH);
	user.setCoordW(targetW);
	board.board[targetH][targetW]->applyStatusesTo(user);
}
