#pragma once
#include <memory>
#include <string>
#include <SFML/Graphics.hpp>
#include "levels/Difficulty.h"
#include "core/Game.h"
#include "core/GameSnapshot.h"
#include "logging/ILogger.h"
#include "visualization/IVisualizer.h"
#include "input/InputHandler.h"
#include "persistence/SaveManager.h"

class Application {
private:
	static constexpr unsigned int boardWidth = 800;
	static constexpr unsigned int boardHeight = 768;
	static constexpr unsigned int hudHeight = 166;
	static constexpr int randomLevelCount = 3;

	sf::RenderWindow window;
	InputHandler input;
	SaveManager saveManager;
	std::unique_ptr<ILogger> logger;
	std::unique_ptr<IVisualizer> visualizer;

	Difficulty selectedDifficulty = Difficulty::Normal;
	bool useCustomVisualizer = false;
	bool useSplitLogFiles = false;
	int logMask = static_cast<int>(LogLevel::ProgramInfo) | static_cast<int>(LogLevel::ProgramError);
	std::string menuNotice;
	std::string saveFilePath = "savegame.txt";
	std::string controlsFilePath = "config/controls.cfg";

	std::unique_ptr<GameSnapshot> pendingLoadSnapshot;

	void rebuildLogger();
	void rebuildVisualizer();
	void cycleDifficulty();
	void runByMode(GameMode mode, std::unique_ptr<GameSnapshot> loadedSnapshot);

	template <typename LevelGenerator>
	void runSession(LevelGenerator generator, std::unique_ptr<GameSnapshot> loadedSnapshot);

public:
	Application();
	void run();
};
