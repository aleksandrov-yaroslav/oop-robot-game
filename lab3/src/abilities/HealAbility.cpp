#include "abilities/HealAbility.h"
#include <memory>
#include "entities/Robot.h"
#include "statuses/ShieldStatus.h"

bool HealAbility::canUse(const Robot&, const GameBoard&, int, int) const { return true; }

void HealAbility::use(Robot& user, GameBoard&, int, int) {
	int missingHealth = user.getMaxHealth() - user.getHealth();
	int excessHealing = healAmount - missingHealth;
	user.heal(healAmount);
	if (excessHealing > 0) user.addStatus(std::make_unique<ShieldStatus>(excessHealing));
}
