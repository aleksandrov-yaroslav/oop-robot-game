#pragma once
#include "items/IItem.h"
#include "entities/Robot.h"

class HealthPotion : public IItem {
private:
	static constexpr int healAmount = 40;

public:
	ItemType getType() const override { return ItemType::HealthPotion; }
	std::string getName() const override { return "HealthPotion"; }
	void use(Robot& user) override { user.heal(healAmount); }
};
