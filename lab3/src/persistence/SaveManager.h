#pragma once
#include <memory>
#include <string>
#include <vector>
#include "levels/Difficulty.h"
#include "entities/Factory.h"
#include "entities/GameBoard.h"
#include "levels/GameMode.h"
#include "levels/GameModifiers.h"
#include "core/GameSnapshot.h"
#include "logging/ILogger.h"
#include "entities/Robot.h"

class SaveManager {
public:
	bool save(const std::string& filePath,
			  GameMode mode,
			  int currentLevel,
			  int totalLevels,
			  Difficulty difficulty,
			  const GameModifiers& modifiers,
			  bool usedAbilityThisTurn,
			  const GameBoard& board,
			  const std::vector<std::unique_ptr<Factory>>& factories,
			  const Robot* player,
			  std::string& errorReason,
			  ILogger* logger = nullptr) const;

	bool load(const std::string& filePath,
			  GameSnapshot& outSnapshot,
			  std::string& errorReason,
			  ILogger* logger = nullptr) const;
};
