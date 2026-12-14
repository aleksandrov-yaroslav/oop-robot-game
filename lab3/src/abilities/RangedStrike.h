#pragma once
#include "abilities/IAbility.h"

class RangedStrike : public IAbility {
private:
	int range = 3;
	int damage = 30;
	int energyCost = 25;
	int burnTurns = 3;
	int upgradeLevel = 0;

public:
	std::string getName() const override { return "RangedStrike"; }
	int getEnergyCost() const override { return energyCost; }
	TargetKind getTargetKind() const override { return TargetKind::Robot; }
	int getRange() const override { return range; }
	int getUpgradeLevel() const override { return upgradeLevel; }
	bool canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const override;
	void use(Robot& user, GameBoard& board, int targetH, int targetW) override;
	void upgrade() override { damage += 10; upgradeLevel++; }
};
