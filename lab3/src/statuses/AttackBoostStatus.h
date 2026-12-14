#pragma once
#include <algorithm>
#include <stdexcept>
#include "statuses/IStatus.h"

class AttackBoostStatus : public IStatus {
private:
	int bonus;
	int turnsLeft;

public:
	AttackBoostStatus(int attackBonus, int turns) : bonus(attackBonus), turnsLeft(turns) {
		if (attackBonus <= 0 || turns <= 0) throw std::invalid_argument("Invalid attack boost parameters");
	}
	StatusType getType() const override { return StatusType::AttackBoost; }
	std::string getName() const override { return "AttackBoost"; }
	void onApply(Robot&) override {}
	void absorb(const IStatus& other) override {
		const AttackBoostStatus& boost = static_cast<const AttackBoostStatus&>(other);
		turnsLeft += boost.turnsLeft;
		bonus = std::max(bonus, boost.bonus);
	}
	bool blocksMovement() const override { return false; }
	bool blocksAbility() override { return false; }
	int absorbDamage(int damage) override { return damage; }
	int attackBonus() const override { return bonus; }
	int onTurnEnd() override { turnsLeft--; return 0; }
	bool isExpired() const override { return turnsLeft <= 0; }
	std::string serialize() const override {
		return "AttackBoost " + std::to_string(bonus) + " " + std::to_string(turnsLeft);
	}
};
