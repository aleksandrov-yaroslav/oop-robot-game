#pragma once
#include "abilities/IAbility.h"

class AreaStrike : public IAbility {
private:
	int radius = 1;
	int damage = 15;
	int energyCost = 20;
	int upgradeLevel = 0;

public:
	std::string getName() const override { return "AreaStrike"; }
	int getEnergyCost() const override { return energyCost; }
	TargetKind getTargetKind() const override { return TargetKind::None; }
	int getRange() const override { return radius; }
	int getUpgradeLevel() const override { return upgradeLevel; }
	bool canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const override;
	void use(Robot& user, GameBoard& board, int targetH, int targetW) override;
	void upgrade() override { radius++; upgradeLevel++; }
};
