#pragma once
#include <stdexcept>
#include "statuses/IStatus.h"

class SlowStatus : public IStatus {
private:
	int turnsLeft;

public:
	explicit SlowStatus(int turns = 1) : turnsLeft(turns) {
		if (turns <= 0) throw std::invalid_argument("Slow duration must be positive");
	}
	StatusType getType() const override { return StatusType::Slow; }
	std::string getName() const override { return "Slow"; }
	void onApply(Robot&) override {}
	void absorb(const IStatus& other) override { turnsLeft += static_cast<const SlowStatus&>(other).turnsLeft; }
	bool blocksMovement() const override { return true; }
	bool blocksAbility() override { return false; }
	int absorbDamage(int damage) override { return damage; }
	int attackBonus() const override { return 0; }
	int onTurnEnd() override { turnsLeft--; return 0; }
	bool isExpired() const override { return turnsLeft <= 0; }
	std::string serialize() const override { return "Slow " + std::to_string(turnsLeft) + " 0"; }
};
