#include "core/PlayerController.h"
#include <stdexcept>

void PlayerController::bind(Robot* playerRobot, GameBoard* gameBoard,
							const GameModifiers& activeModifiers, ILogger* eventLogger) {
	if (playerRobot == nullptr || gameBoard == nullptr) {
		throw std::invalid_argument("PlayerController requires valid robot and board");
	}
	player = playerRobot;
	board = gameBoard;
	modifiers = activeModifiers;
	logger = eventLogger;
	isTargeting = false;
	cursorH = player->getCoordH();
	cursorW = player->getCoordW();
}

void PlayerController::logEvent(LogLevel level, const std::string& text) const {
	if (logger != nullptr) logger->log(level, text);
}

PlayerController::Mode PlayerController::getMode() const {
	if (player == nullptr) return Mode::Normal;
	if (player->getPendingAbilityChoices() > 0) return Mode::ChoosingAbility;
	return isTargeting ? Mode::Targeting : Mode::Normal;
}

int PlayerController::getCursorH() const { return cursorH; }
int PlayerController::getCursorW() const { return cursorW; }
const std::string& PlayerController::getMessage() const { return message; }
void PlayerController::setMessage(const std::string& newMessage) { message = newMessage; }

void PlayerController::resetTurnState() { usedAbilityThisTurn = false; }
bool PlayerController::hasUsedAbilityThisTurn() const { return usedAbilityThisTurn; }
void PlayerController::setUsedAbilityThisTurn(bool used) { usedAbilityThisTurn = used; }

bool PlayerController::getDirection(CommandType command, int& deltaH, int& deltaW) const {
	deltaH = 0;
	deltaW = 0;
	switch (command) {
		case CommandType::Left: deltaW = -1; return true;
		case CommandType::Right: deltaW = 1; return true;
		case CommandType::Up: deltaH = -1; return true;
		case CommandType::Down: deltaH = 1; return true;
		default: return false;
	}
}

bool PlayerController::toAbilityType(CommandType command, AbilityType& type) const {
	int slot = static_cast<int>(command) - static_cast<int>(CommandType::Slot1);
	if (slot < 0 || slot >= static_cast<int>(AbilityType::Count)) return false;
	type = static_cast<AbilityType>(slot);
	return true;
}

bool PlayerController::toItemIndex(CommandType command, std::size_t& index) const {
	int slot = static_cast<int>(command) - static_cast<int>(CommandType::Item1);
	if (slot < 0 || slot >= static_cast<int>(Inventory::capacity)) return false;
	index = static_cast<std::size_t>(slot);
	return true;
}

CommandType PlayerController::handleCommand(CommandType command) {
	if (player == nullptr || board == nullptr) return CommandType::None;
	switch (getMode()) {
		case Mode::ChoosingAbility: chooseAbility(command); return CommandType::None;
		case Mode::Targeting: handleTargeting(command); return CommandType::None;
		default: return handleNormal(command);
	}
}

void PlayerController::chooseAbility(CommandType command) {
	AbilityType type;
	if (!toAbilityType(command, type)) return;
	if (player->getAbilities().has(type)) {
		if (modifiers.hasForbidAbilityUpgrades()) {
			message = "Ability upgrades are disabled by difficulty modifier";
			logEvent(LogLevel::GameError, "Player tried to upgrade ability while upgrades are forbidden");
			return;
		}
		player->getAbilities().upgrade(type);
		message = player->getAbilities().getName(type) + " upgraded";
		logEvent(LogLevel::GameInfo, "Player upgraded " + player->getAbilities().getName(type));
	} else {
		player->getAbilities().learn(type);
		message = player->getAbilities().getName(type) + " learned";
		logEvent(LogLevel::GameInfo, "Player learned " + player->getAbilities().getName(type));
	}
	player->consumeAbilityChoice();
}

CommandType PlayerController::handleNormal(CommandType command) {
	AbilityType type;
	if (toAbilityType(command, type)) {
		selectAbility(type);
		return CommandType::None;
	}
	std::size_t itemIndex;
	if (toItemIndex(command, itemIndex)) {
		useItem(itemIndex);
		return CommandType::None;
	}
	int deltaH, deltaW;
	bool isTurnCommand = getDirection(command, deltaH, deltaW) || command == CommandType::EndTurn;
	return isTurnCommand ? command : CommandType::None;
}

void PlayerController::selectAbility(AbilityType type) {
	if (modifiers.hasSingleAbilityPerTurn() && usedAbilityThisTurn) {
		message = "Only 1 ability per turn is allowed";
		logEvent(LogLevel::GameError, "Player exceeded 1 ability per turn limit");
		return;
	}
	IAbility* ability = player->getAbilities().get(type);
	if (ability == nullptr) {
		message = "Ability is not learned";
		logEvent(LogLevel::GameError, "Player tried to use unlearned ability");
	} else if (ability->getTargetKind() == TargetKind::None) {
		tryUseAbility(type, player->getCoordH(), player->getCoordW());
	} else {
		isTargeting = true;
		selectedAbility = type;
		cursorH = player->getCoordH();
		cursorW = player->getCoordW();
	}
}

void PlayerController::handleTargeting(CommandType command) {
	if (command == CommandType::Cancel) {
		isTargeting = false;
		message = "Targeting canceled";
	} else if (command == CommandType::Confirm) {
		isTargeting = false;
		tryUseAbility(selectedAbility, cursorH, cursorW);
	} else {
		moveCursor(command);
	}
}

void PlayerController::moveCursor(CommandType command) {
	int deltaH, deltaW;
	if (!getDirection(command, deltaH, deltaW)) return;
	int range = player->getAbilities().get(selectedAbility)->getRange();
	int newH = cursorH + deltaH;
	int newW = cursorW + deltaW;
	if (!board->isInside(newH, newW)) {
		logEvent(LogLevel::GameError, "Ability cursor tried to leave board bounds");
		return;
	}
	if (board->getDistance(player->getCoordH(), player->getCoordW(), newH, newW) <= range) {
		cursorH = newH;
		cursorW = newW;
	} else {
		logEvent(LogLevel::GameError, "Ability cursor exceeded ability range");
	}
}

void PlayerController::tryUseAbility(AbilityType type, int targetH, int targetW) {
	std::string name = player->getAbilities().getName(type);
	if (player->useAbility(type, *board, targetH, targetW)) {
		usedAbilityThisTurn = true;
		message = name + " used";
		logEvent(LogLevel::GameInfo, "Player used " + name + " at (" +
				 std::to_string(targetH) + "," + std::to_string(targetW) + ")");
	} else {
		message = "Cannot use " + name;
		logEvent(LogLevel::GameError, "Invalid target or not enough energy for " + name +
				 " at (" + std::to_string(targetH) + "," + std::to_string(targetW) + ")");
	}
}

void PlayerController::useItem(std::size_t index) {
	Inventory* inventory = player->getInventory();
	if (inventory == nullptr || index >= inventory->size()) {
		message = "Inventory slot is empty";
		logEvent(LogLevel::GameError, "Player tried to use empty inventory slot");
		return;
	}
	std::string name = inventory->getNames()[index];
	inventory->use(index, *player);
	message = name + " used";
	logEvent(LogLevel::GameInfo, "Player used item " + name);
}
