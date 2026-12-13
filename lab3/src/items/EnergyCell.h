#pragma once
#include "items/IItem.h"
#include "entities/Robot.h"

class EnergyCell : public IItem {
private:
	static constexpr int energyAmount = 40;

public:
	ItemType getType() const override { return ItemType::EnergyCell; }
	std::string getName() const override { return "EnergyCell"; }
	void use(Robot& user) override { user.restoreEnergy(energyAmount); }
};
