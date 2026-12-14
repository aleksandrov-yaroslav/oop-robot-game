#pragma once
#include <algorithm>
#include "abilities/IAbility.h"

class TeleportAbility : public IAbility {
private:
	int range = 5;
	int energyCost = 30;
	int minEnergyCost = 5;
	int upgradeLevel = 0;

public:
	std::string getName() const override { return "Teleport"; }
	int getEnergyCost() const override { return energyCost; }
	TargetKind getTargetKind() const override { return TargetKind::Cell; }
	int getRange() const override { return range; }
	int getUpgradeLevel() const override { return upgradeLevel; }
	bool canUse(const Robot& user, const GameBoard& board, int targetH, int targetW) const override;
	void use(Robot& user, GameBoard& board, int targetH, int targetW) override;
	void upgrade() override { energyCost = std::max(minEnergyCost, energyCost - 5); upgradeLevel++; }
};
