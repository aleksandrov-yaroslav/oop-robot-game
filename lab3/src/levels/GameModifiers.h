#pragma once
#include <string>
#include "levels/Difficulty.h"

class GameModifiers {
private:
	bool singleAbilityPerTurn = false;
	bool randomStatusEachTurn = false;
	bool keepStatusesBetweenLevels = false;
	bool forbidAbilityUpgrades = false;

public:
	GameModifiers() = default;
	GameModifiers(bool singleAbility, bool randomStatus, bool keepStatuses, bool noUpgrades);

	void rollForDifficulty(Difficulty difficulty);

	bool hasSingleAbilityPerTurn() const;
	bool hasRandomStatusEachTurn() const;
	bool hasKeepStatusesBetweenLevels() const;
	bool hasForbidAbilityUpgrades() const;

	int getEnemyRankBonus(Difficulty difficulty) const;
	std::string describe() const;
	std::string difficultyName(Difficulty difficulty) const;
};
