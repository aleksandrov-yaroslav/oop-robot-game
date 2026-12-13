#pragma once
#include "statuses/IStatus.h"

class ItemPickupStatus : public IStatus {
public:
	StatusType getType() const override { return StatusType::ItemPickup; }
	std::string getName() const override { return "ItemPickup"; }
	void onApply(Robot& owner) override;
	void absorb(const IStatus&) override {}
	bool blocksMovement() const override { return false; }
	bool blocksAbility() override { return false; }
	int absorbDamage(int damage) override { return damage; }
	int attackBonus() const override { return 0; }
	int onTurnEnd() override { return 0; }
	bool isExpired() const override { return true; }
	std::string serialize() const override { return "ItemPickup 0 0"; }
};
