#pragma once
#include "items/IItem.h"
#include "entities/Robot.h"
#include "statuses/StatusCreator.h"

class AttackBoostItem : public IItem {
public:
	ItemType getType() const override { return ItemType::AttackBoost; }
	std::string getName() const override { return "AttackBoost"; }
	void use(Robot& user) override {
		StatusCreator creator;
		user.addStatus(creator.create(StatusType::AttackBoost));
	}
};
