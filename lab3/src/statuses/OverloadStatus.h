#pragma once
#include "statuses/IStatus.h"

class OverloadStatus : public IStatus {
private:
	bool used = false;

public:
	StatusType getType() const override { return StatusType::Overload; }
	std::string getName() const override { return "Overload"; }
	void onApply(Robot&) override {}
	void absorb(const IStatus&) override {}
	bool blocksMovement() const override { return false; }
	bool blocksAbility() override { used = true; return true; }
	int absorbDamage(int damage) override { return damage; }
	int attackBonus() const override { return 0; }
	int onTurnEnd() override { return 0; }
	bool isExpired() const override { return used; }
	std::string serialize() const override { return "Overload 1 0"; }
};
