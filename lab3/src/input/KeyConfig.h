#pragma once
#include <map>
#include <string>
#include <SFML/Graphics.hpp>
#include "core/CommandType.h"
#include "logging/ILogger.h"

class KeyConfig {
private:
	std::map<sf::Keyboard::Key, CommandType> keyToCommand;
	std::string notice;

	void setDefaults();
	bool parseCommand(const std::string& name, CommandType& outCommand) const;
	bool parseKey(const std::string& name, sf::Keyboard::Key& outKey) const;

public:
	KeyConfig();
	bool loadFromFile(const std::string& filePath, ILogger* logger = nullptr);
	CommandType translate(sf::Keyboard::Key key) const;
	const std::string& getNotice() const;
};
