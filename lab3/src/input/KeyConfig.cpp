#include "input/KeyConfig.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

KeyConfig::KeyConfig() { setDefaults(); }

void KeyConfig::setDefaults() {
	keyToCommand.clear();
	keyToCommand[sf::Keyboard::Key::Left] = CommandType::Left;
	keyToCommand[sf::Keyboard::Key::Right] = CommandType::Right;
	keyToCommand[sf::Keyboard::Key::Up] = CommandType::Up;
	keyToCommand[sf::Keyboard::Key::Down] = CommandType::Down;
	keyToCommand[sf::Keyboard::Key::Space] = CommandType::EndTurn;
	keyToCommand[sf::Keyboard::Key::Enter] = CommandType::Confirm;
	keyToCommand[sf::Keyboard::Key::Escape] = CommandType::Cancel;
	keyToCommand[sf::Keyboard::Key::Tab] = CommandType::CycleView;
	keyToCommand[sf::Keyboard::Key::Num1] = CommandType::Slot1;
	keyToCommand[sf::Keyboard::Key::Num2] = CommandType::Slot2;
	keyToCommand[sf::Keyboard::Key::Num3] = CommandType::Slot3;
	keyToCommand[sf::Keyboard::Key::Num4] = CommandType::Slot4;
	keyToCommand[sf::Keyboard::Key::Num5] = CommandType::Item1;
	keyToCommand[sf::Keyboard::Key::Num6] = CommandType::Item2;
	keyToCommand[sf::Keyboard::Key::Num7] = CommandType::Item3;
	keyToCommand[sf::Keyboard::Key::Num8] = CommandType::Item4;
	keyToCommand[sf::Keyboard::Key::F5] = CommandType::SaveGame;
	keyToCommand[sf::Keyboard::Key::F9] = CommandType::LoadGame;
	keyToCommand[sf::Keyboard::Key::M] = CommandType::OpenMenu;
}

bool KeyConfig::parseCommand(const std::string& name, CommandType& outCommand) const {
	static const std::map<std::string, CommandType> table = {
		{"Left", CommandType::Left}, {"Right", CommandType::Right},
		{"Up", CommandType::Up}, {"Down", CommandType::Down},
		{"EndTurn", CommandType::EndTurn}, {"Confirm", CommandType::Confirm},
		{"Cancel", CommandType::Cancel}, {"CycleView", CommandType::CycleView},
		{"Slot1", CommandType::Slot1}, {"Slot2", CommandType::Slot2},
		{"Slot3", CommandType::Slot3}, {"Slot4", CommandType::Slot4},
		{"Item1", CommandType::Item1}, {"Item2", CommandType::Item2},
		{"Item3", CommandType::Item3}, {"Item4", CommandType::Item4},
		{"SaveGame", CommandType::SaveGame}, {"LoadGame", CommandType::LoadGame},
		{"OpenMenu", CommandType::OpenMenu}
	};
	auto it = table.find(name);
	if (it == table.end()) return false;
	outCommand = it->second;
	return true;
}

bool KeyConfig::parseKey(const std::string& name, sf::Keyboard::Key& outKey) const {
	static const std::map<std::string, sf::Keyboard::Key> table = {
		{"Left", sf::Keyboard::Key::Left}, {"Right", sf::Keyboard::Key::Right},
		{"Up", sf::Keyboard::Key::Up}, {"Down", sf::Keyboard::Key::Down},
		{"Space", sf::Keyboard::Key::Space}, {"Enter", sf::Keyboard::Key::Enter},
		{"Escape", sf::Keyboard::Key::Escape}, {"Tab", sf::Keyboard::Key::Tab},
		{"Num0", sf::Keyboard::Key::Num0}, {"Num1", sf::Keyboard::Key::Num1},
		{"Num2", sf::Keyboard::Key::Num2}, {"Num3", sf::Keyboard::Key::Num3},
		{"Num4", sf::Keyboard::Key::Num4}, {"Num5", sf::Keyboard::Key::Num5},
		{"Num6", sf::Keyboard::Key::Num6}, {"Num7", sf::Keyboard::Key::Num7},
		{"Num8", sf::Keyboard::Key::Num8}, {"Num9", sf::Keyboard::Key::Num9},
		{"A", sf::Keyboard::Key::A}, {"B", sf::Keyboard::Key::B}, {"C", sf::Keyboard::Key::C},
		{"D", sf::Keyboard::Key::D}, {"E", sf::Keyboard::Key::E}, {"F", sf::Keyboard::Key::F},
		{"G", sf::Keyboard::Key::G}, {"H", sf::Keyboard::Key::H}, {"I", sf::Keyboard::Key::I},
		{"J", sf::Keyboard::Key::J}, {"K", sf::Keyboard::Key::K}, {"L", sf::Keyboard::Key::L},
		{"M", sf::Keyboard::Key::M}, {"N", sf::Keyboard::Key::N}, {"O", sf::Keyboard::Key::O},
		{"P", sf::Keyboard::Key::P}, {"Q", sf::Keyboard::Key::Q}, {"R", sf::Keyboard::Key::R},
		{"S", sf::Keyboard::Key::S}, {"T", sf::Keyboard::Key::T}, {"U", sf::Keyboard::Key::U},
		{"V", sf::Keyboard::Key::V}, {"W", sf::Keyboard::Key::W}, {"X", sf::Keyboard::Key::X},
		{"Y", sf::Keyboard::Key::Y}, {"Z", sf::Keyboard::Key::Z},
		{"F1", sf::Keyboard::Key::F1}, {"F2", sf::Keyboard::Key::F2}, {"F3", sf::Keyboard::Key::F3},
		{"F4", sf::Keyboard::Key::F4}, {"F5", sf::Keyboard::Key::F5}, {"F6", sf::Keyboard::Key::F6},
		{"F7", sf::Keyboard::Key::F7}, {"F8", sf::Keyboard::Key::F8}, {"F9", sf::Keyboard::Key::F9},
		{"F10", sf::Keyboard::Key::F10}, {"F11", sf::Keyboard::Key::F11}, {"F12", sf::Keyboard::Key::F12}
	};
	auto it = table.find(name);
	if (it == table.end()) return false;
	outKey = it->second;
	return true;
}

bool KeyConfig::loadFromFile(const std::string& filePath, ILogger* logger) {
	constexpr std::size_t requiredCommandCount = 19;
	std::ifstream in(filePath);
	auto fallback = [&](const std::string& reason) {
		setDefaults();
		notice = "Controls config error (" + reason + "). Defaults applied.";
		std::cerr << notice << "\n";
		if (logger != nullptr) logger->log(LogLevel::ProgramError, notice);
		return false;
	};

	if (!in.is_open()) return fallback("file not found: " + filePath);

	std::map<sf::Keyboard::Key, CommandType> parsedMap;
	std::set<CommandType> assignedCommands;
	std::string line;
	while (std::getline(in, line)) {
		if (line.empty() || line[0] == '#') continue;
		std::istringstream row(line);
		std::string cmdName, keyName, extra;
		if (!(row >> cmdName >> keyName) || (row >> extra)) {
			return fallback("invalid line syntax");
		}
		CommandType cmd;
		sf::Keyboard::Key key;
		if (!parseCommand(cmdName, cmd)) return fallback("unknown command " + cmdName);
		if (!parseKey(keyName, key)) return fallback("unknown key " + keyName);
		if (assignedCommands.count(cmd) > 0) return fallback("duplicate command " + cmdName);
		if (parsedMap.count(key) > 0) return fallback("duplicate key " + keyName);

		assignedCommands.insert(cmd);
		parsedMap[key] = cmd;
	}

	if (assignedCommands.size() != requiredCommandCount) {
		return fallback("not all commands are bound");
	}

	keyToCommand = std::move(parsedMap);
	notice = "Controls loaded from " + filePath;
	if (logger != nullptr) logger->log(LogLevel::ProgramInfo, notice);
	return true;
}

CommandType KeyConfig::translate(sf::Keyboard::Key key) const {
	auto it = keyToCommand.find(key);
	return it == keyToCommand.end() ? CommandType::None : it->second;
}

const std::string& KeyConfig::getNotice() const { return notice; }
