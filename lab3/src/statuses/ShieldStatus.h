#pragma once
#include <stdexcept>
#include "statuses/IStatus.h"

class ShieldStatus : public IStatus {
private:
	int blockedDamageLeft;

public:
	explicit ShieldStatus(int amount) : blockedDamageLeft(amount) {
		if (amount <= 0) throw std::invalid_argument("Shield amount must be positive");
	}
	StatusType getType() const override { return StatusType::Shield; }
	std::string getName() const override { return "Shield"; }
	void onApply(Robot&) override {}
	void absorb(const IStatus& other) override { blockedDamageLeft += static_cast<const ShieldStatus&>(other).blockedDamageLeft; }
	bool blocksMovement() const override { return false; }
	bool blocksAbility() override { return false; }
	int absorbDamage(int damage) override {
		if (damage <= blockedDamageLeft) {
			blockedDamageLeft -= damage;
			return 0;
		}
		int remainingDamage = damage - blockedDamageLeft;
		blockedDamageLeft = 0;
		return remainingDamage;
	}
	int attackBonus() const override { return 0; }
	int onTurnEnd() override { return 0; }
	bool isExpired() const override { return blockedDamageLeft <= 0; }
	std::string serialize() const override { return "Shield " + std::to_string(blockedDamageLeft) + " 0"; }
};
