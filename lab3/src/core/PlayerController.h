#pragma once
#include <cstddef>
#include <string>
#include "abilities/AbilityType.h"
#include "core/CommandType.h"
#include "entities/GameBoard.h"
#include "levels/GameModifiers.h"
#include "logging/ILogger.h"
#include "entities/Robot.h"

class PlayerController {
public:
	enum class Mode { Normal, Targeting, ChoosingAbility };

private:
	Robot* player = nullptr;
	GameBoard* board = nullptr;
	ILogger* logger = nullptr;
	GameModifiers modifiers;
	bool isTargeting = false;
	bool usedAbilityThisTurn = false;
	AbilityType selectedAbility = AbilityType::AreaStrike;
	int cursorH = 0;
	int cursorW = 0;
	std::string message;

	bool toAbilityType(CommandType command, AbilityType& type) const;
	bool toItemIndex(CommandType command, std::size_t& index) const;
	void chooseAbility(CommandType command);
	CommandType handleNormal(CommandType command);
	void handleTargeting(CommandType command);
	void selectAbility(AbilityType type);
	void tryUseAbility(AbilityType type, int targetH, int targetW);
	void useItem(std::size_t index);
	void moveCursor(CommandType command);
	void logEvent(LogLevel level, const std::string& text) const;

public:
	PlayerController() = default;
	void bind(Robot* playerRobot, GameBoard* gameBoard, const GameModifiers& activeModifiers, ILogger* eventLogger);

	CommandType handleCommand(CommandType command);
	bool getDirection(CommandType command, int& deltaH, int& deltaW) const;
	void resetTurnState();
	bool hasUsedAbilityThisTurn() const;
	void setUsedAbilityThisTurn(bool used);

	Mode getMode() const;
	int getCursorH() const;
	int getCursorW() const;
	const std::string& getMessage() const;
	void setMessage(const std::string& newMessage);
};
