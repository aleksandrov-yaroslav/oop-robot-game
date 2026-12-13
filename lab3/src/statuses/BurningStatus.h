#pragma once
#include <stdexcept>
#include "statuses/IStatus.h"

class BurningStatus : public IStatus {
private:
	int turnsLeft;
	int damagePerTurn;

public:
	explicit BurningStatus(int turns, int damage = 5) : turnsLeft(turns), damagePerTurn(damage) {
		if (turns <= 0 || damage < 0) throw std::invalid_argument("Invalid burning parameters");
	}
	StatusType getType() const override { return StatusType::Burning; }
	std::string getName() const override { return "Burning"; }
	void onApply(Robot&) override {}
	void absorb(const IStatus& other) override { turnsLeft += static_cast<const BurningStatus&>(other).turnsLeft; }
	bool blocksMovement() const override { return false; }
	bool blocksAbility() override { return false; }
	int absorbDamage(int damage) override { return damage; }
	int attackBonus() const override { return 0; }
	int onTurnEnd() override { turnsLeft--; return damagePerTurn; }
	bool isExpired() const override { return turnsLeft <= 0; }
	std::string serialize() const override {
		return "Burning " + std::to_string(turnsLeft) + " " + std::to_string(damagePerTurn);
	}
};
