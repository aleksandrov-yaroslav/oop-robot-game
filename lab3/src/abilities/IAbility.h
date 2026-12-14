#pragma once
#include <string>
#include "abilities/TargetKind.h"

class Robot;
class GameBoard;

class IAbility {
public:
	virtual ~IAbility() = default;
	virtual std::string getName() const = 0;
	virtual int getEnergyCost() const = 0;
	virtual TargetKind getTargetKind() const = 0;
	virtual int getRange() const = 0;
	virtual int getUpgradeLevel() const = 0;
	virtual bool canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const = 0;
	virtual void use(Robot& user, GameBoard& board, int targetH, int targetW) = 0;
	virtual void upgrade() = 0;
};
