#include "levels/GameModifiers.h"
#include <algorithm>
#include <array>
#include <random>

GameModifiers::GameModifiers(bool singleAbility, bool randomStatus, bool keepStatuses, bool noUpgrades)
	: singleAbilityPerTurn(singleAbility),
	  randomStatusEachTurn(randomStatus),
	  keepStatusesBetweenLevels(keepStatuses),
	  forbidAbilityUpgrades(noUpgrades) {}

void GameModifiers::rollForDifficulty(Difficulty difficulty) {
	singleAbilityPerTurn = false;
	randomStatusEachTurn = false;
	keepStatusesBetweenLevels = false;
	forbidAbilityUpgrades = false;

	int modifierCount = 0;
	if (difficulty == Difficulty::Normal) modifierCount = 1;
	else if (difficulty == Difficulty::Hard) modifierCount = 2;
	if (modifierCount == 0) return;

	std::array<int, 4> pool = {0, 1, 2, 3};
	std::mt19937 generator(std::random_device{}());
	std::shuffle(pool.begin(), pool.end(), generator);

	for (int i = 0; i < modifierCount; i++) {
		if (pool[i] == 0) singleAbilityPerTurn = true;
		else if (pool[i] == 1) randomStatusEachTurn = true;
		else if (pool[i] == 2) keepStatusesBetweenLevels = true;
		else if (pool[i] == 3) forbidAbilityUpgrades = true;
	}
}

bool GameModifiers::hasSingleAbilityPerTurn() const { return singleAbilityPerTurn; }
bool GameModifiers::hasRandomStatusEachTurn() const { return randomStatusEachTurn; }
bool GameModifiers::hasKeepStatusesBetweenLevels() const { return keepStatusesBetweenLevels; }
bool GameModifiers::hasForbidAbilityUpgrades() const { return forbidAbilityUpgrades; }

int GameModifiers::getEnemyRankBonus(Difficulty difficulty) const {
	if (difficulty == Difficulty::Normal) return 1;
	if (difficulty == Difficulty::Hard) return 2;
	return 0;
}

std::string GameModifiers::describe() const {
	std::string result;
	if (singleAbilityPerTurn) result += "[1-Abil/Turn] ";
	if (randomStatusEachTurn) result += "[RandStatus] ";
	if (keepStatusesBetweenLevels) result += "[KeepStatus] ";
	if (forbidAbilityUpgrades) result += "[NoUpgrades] ";
	return result.empty() ? "none" : result;
}

std::string GameModifiers::difficultyName(Difficulty difficulty) const {
	if (difficulty == Difficulty::Easy) return "Easy";
	if (difficulty == Difficulty::Normal) return "Normal";
	return "Hard";
}
