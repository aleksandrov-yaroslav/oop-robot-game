#include "core/Application.h"
#include <exception>
#include "visualization/CustomFileRenderStyle.h"
#include "levels/EndlessLevelGenerator.h"
#include "logging/EventLogger.h"
#include "levels/FixedLevelGenerator.h"
#include "visualization/GameVisualizer.h"
#include "levels/RandomLevelGenerator.h"
#include "logging/SingleFileSink.h"
#include "logging/SplitFileSink.h"
#include "visualization/StandardRenderStyle.h"

Application::Application()
	: window(sf::VideoMode(sf::Vector2u(boardWidth, boardHeight + hudHeight)), "Robot Game") {
	rebuildLogger();
	rebuildVisualizer();
	input.loadConfig(controlsFilePath, logger.get());
	menuNotice = input.getConfigNotice();
}

void Application::rebuildLogger() {
	if (useSplitLogFiles) {
		logger = std::make_unique<EventLogger<SplitFileSink>>(logMask);
	} else {
		logger = std::make_unique<EventLogger<SingleFileSink>>(logMask);
	}
}

void Application::rebuildVisualizer() {
	if (useCustomVisualizer) {
		visualizer = std::make_unique<GameVisualizer<CustomFileRenderStyle>>(boardHeight, logger.get());
	} else {
		visualizer = std::make_unique<GameVisualizer<StandardRenderStyle>>(boardHeight, logger.get());
	}
}

void Application::cycleDifficulty() {
	if (selectedDifficulty == Difficulty::Easy) selectedDifficulty = Difficulty::Normal;
	else if (selectedDifficulty == Difficulty::Normal) selectedDifficulty = Difficulty::Hard;
	else selectedDifficulty = Difficulty::Easy;
}

template <typename LevelGenerator>
void Application::runSession(LevelGenerator generator, std::unique_ptr<GameSnapshot> loadedSnapshot) {
	Game<LevelGenerator> game(std::move(generator), logger.get());
	if (loadedSnapshot != nullptr) {
		game.restoreState(std::move(*loadedSnapshot));
	} else {
		game.startNewGame(selectedDifficulty);
	}

	while (window.isOpen()) {
		if (game.isGameOver()) {
			visualizer->drawEndScreen(window, game.isVictory(), game.getCurrentLevel());
			MenuAction action = input.readMenuAction(window);
			if (action == MenuAction::Close || action == MenuAction::Confirm) {
				logger->log(LogLevel::ProgramInfo, "Returned to menu from end screen");
				return;
			}
			continue;
		}

		CommandType command = input.readCommand(window);
		if (command == CommandType::Close) {
			window.close();
			return;
		} else if (command == CommandType::OpenMenu) {
			logger->log(LogLevel::ProgramInfo, "Player exited to main menu");
			menuNotice = "Returned to main menu";
			return;
		} else if (command == CommandType::CycleView) {
			visualizer->cycleViewMode();
		} else if (command == CommandType::SaveGame && game.canSaveOrLoad()) {
			std::string error;
			bool ok = saveManager.save(saveFilePath, game.getMode(), game.getCurrentLevel(),
									   game.getTotalLevels(), game.getDifficulty(), game.getModifiers(),
									   game.hasUsedAbilityThisTurn(), game.getBoard(),
									   game.getFactories(), game.getPlayer(), error, logger.get());
			game.setMessage(ok ? "Game saved" : error);
		} else if (command == CommandType::LoadGame && game.canSaveOrLoad()) {
			std::unique_ptr<GameSnapshot> loaded = std::make_unique<GameSnapshot>();
			std::string error;
			if (saveManager.load(saveFilePath, *loaded, error, logger.get())) {
				if (loaded->mode == game.getMode()) {
					game.restoreState(std::move(*loaded));
				} else {
					pendingLoadSnapshot = std::move(loaded);
					return;
				}
			} else {
				game.setMessage(error);
			}
		} else if (command != CommandType::None) {
			game.processCommand(command);
		}

		if (!game.isGameOver()) {
			visualizer->drawGame(window, game.getBoard(), game.getPlayer(), game.getController(),
								 game.getCurrentLevel(), game.getTotalLevels(),
								 game.getDifficulty(), game.getModifiers());
		}
	}
}

void Application::runByMode(GameMode mode, std::unique_ptr<GameSnapshot> loadedSnapshot) {
	try {
		if (mode == GameMode::Fixed) {
			runSession(FixedLevelGenerator("config/levels.txt"), std::move(loadedSnapshot));
		} else if (mode == GameMode::Random) {
			runSession(RandomLevelGenerator<randomLevelCount>(), std::move(loadedSnapshot));
		} else {
			runSession(EndlessLevelGenerator(), std::move(loadedSnapshot));
		}
	} catch (const std::exception& ex) {
		menuNotice = std::string("Error: ") + ex.what();
		logger->log(LogLevel::ProgramError, menuNotice);
	}
}

void Application::run() {
	while (window.isOpen()) {
		if (pendingLoadSnapshot != nullptr) {
			std::unique_ptr<GameSnapshot> snap = std::move(pendingLoadSnapshot);
			runByMode(snap->mode, std::move(snap));
			continue;
		}

		std::string sinkName = useSplitLogFiles ? "Split files (game_info.log / game_errors.log)" : "Single file (game.log)";
		visualizer->drawMenu(window, selectedDifficulty, visualizer->getStyleName(), sinkName, logMask, menuNotice);

		MenuAction action = input.readMenuAction(window);
		switch (action) {
			case MenuAction::Close:
				window.close();
				break;
			case MenuAction::StartFixed:
				runByMode(GameMode::Fixed, nullptr);
				break;
			case MenuAction::StartRandom:
				runByMode(GameMode::Random, nullptr);
				break;
			case MenuAction::StartEndless:
				runByMode(GameMode::Endless, nullptr);
				break;
			case MenuAction::LoadGame: {
				std::unique_ptr<GameSnapshot> loaded = std::make_unique<GameSnapshot>();
				std::string error;
				if (saveManager.load(saveFilePath, *loaded, error, logger.get())) {
					runByMode(loaded->mode, std::move(loaded));
				} else {
					menuNotice = error;
				}
				break;
			}
			case MenuAction::CycleDifficulty:
				cycleDifficulty();
				break;
			case MenuAction::CycleVisualStyle:
				useCustomVisualizer = !useCustomVisualizer;
				rebuildVisualizer();
				if (!visualizer->getStyleNotice().empty()) menuNotice = visualizer->getStyleNotice();
				break;
			case MenuAction::CycleLogSink:
				useSplitLogFiles = !useSplitLogFiles;
				rebuildLogger();
				break;
			case MenuAction::ToggleProgramInfo:
				logger->toggleLevel(LogLevel::ProgramInfo);
				logMask = logger->getEnabledMask();
				break;
			case MenuAction::ToggleGameInfo:
				logger->toggleLevel(LogLevel::GameInfo);
				logMask = logger->getEnabledMask();
				break;
			case MenuAction::ToggleProgramError:
				logger->toggleLevel(LogLevel::ProgramError);
				logMask = logger->getEnabledMask();
				break;
			case MenuAction::ToggleGameError:
				logger->toggleLevel(LogLevel::GameError);
				logMask = logger->getEnabledMask();
				break;
			default:
				break;
		}
	}
}
