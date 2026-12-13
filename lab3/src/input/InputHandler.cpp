#include "input/InputHandler.h"
#include <optional>

bool InputHandler::loadConfig(const std::string& filePath, ILogger* logger) {
	return keyConfig.loadFromFile(filePath, logger);
}

const std::string& InputHandler::getConfigNotice() const { return keyConfig.getNotice(); }

CommandType InputHandler::readCommand(sf::RenderWindow& window) {
	while (const std::optional<sf::Event> event = window.pollEvent()) {
		if (event->is<sf::Event::Closed>()) return CommandType::Close;
		if (const auto* keyPress = event->getIf<sf::Event::KeyPressed>()) {
			CommandType command = keyConfig.translate(keyPress->code);
			if (command != CommandType::None) return command;
		}
	}
	return CommandType::None;
}

MenuAction InputHandler::translateMenuKey(sf::Keyboard::Key key) const {
	switch (key) {
		case sf::Keyboard::Key::Num1: return MenuAction::StartFixed;
		case sf::Keyboard::Key::Num2: return MenuAction::StartRandom;
		case sf::Keyboard::Key::Num3: return MenuAction::StartEndless;
		case sf::Keyboard::Key::Num4: return MenuAction::LoadGame;
		case sf::Keyboard::Key::D: return MenuAction::CycleDifficulty;
		case sf::Keyboard::Key::V: return MenuAction::CycleVisualStyle;
		case sf::Keyboard::Key::L: return MenuAction::CycleLogSink;
		case sf::Keyboard::Key::F1: return MenuAction::ToggleProgramInfo;
		case sf::Keyboard::Key::F2: return MenuAction::ToggleGameInfo;
		case sf::Keyboard::Key::F3: return MenuAction::ToggleProgramError;
		case sf::Keyboard::Key::F4: return MenuAction::ToggleGameError;
		case sf::Keyboard::Key::Enter: return MenuAction::Confirm;
		case sf::Keyboard::Key::Escape: return MenuAction::Close;
		default: return MenuAction::None;
	}
}

MenuAction InputHandler::readMenuAction(sf::RenderWindow& window) {
	while (const std::optional<sf::Event> event = window.pollEvent()) {
		if (event->is<sf::Event::Closed>()) return MenuAction::Close;
		if (const auto* keyPress = event->getIf<sf::Event::KeyPressed>()) {
			MenuAction action = translateMenuKey(keyPress->code);
			if (action != MenuAction::None) return action;
		}
	}
	return MenuAction::None;
}
