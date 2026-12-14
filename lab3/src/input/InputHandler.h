#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "core/CommandType.h"
#include "logging/ILogger.h"
#include "input/KeyConfig.h"
#include "core/MenuAction.h"

class InputHandler {
private:
	KeyConfig keyConfig;

	MenuAction translateMenuKey(sf::Keyboard::Key key) const;

public:
	bool loadConfig(const std::string& filePath, ILogger* logger = nullptr);
	const std::string& getConfigNotice() const;
	CommandType readCommand(sf::RenderWindow& window);
	MenuAction readMenuAction(sf::RenderWindow& window);
};
