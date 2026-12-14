#pragma once
#include <algorithm>
#include <array>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "core/CommandType.h"
#include "levels/Difficulty.h"
#include "entities/EnemyBrain.h"
#include "entities/Factory.h"
#include "entities/GameBoard.h"
#include "levels/GameMode.h"
#include "levels/GameModifiers.h"
#include "core/GameSnapshot.h"
#include "logging/ILogger.h"
#include "levels/LevelData.h"
#include "core/PlayerController.h"
#include "entities/Robot.h"
#include "statuses/StatusCreator.h"

template <typename LevelGenerator>
class Game {
private:
	static constexpr int killExperience = 60;
	static constexpr std::array<StatusType, 4> randomTurnStatuses = {
		StatusType::Slow, StatusType::Overload, StatusType::Burning, StatusType::Shield
	};

	LevelGenerator levelGenerator;
	ILogger* logger = nullptr;
	GameBoard board;
	Robot* mainRobot = nullptr;
	std::vector<std::unique_ptr<Factory>> factories;
	PlayerController controller;
	EnemyBrain enemyBrain;
	Difficulty difficulty = Difficulty::Normal;
	GameModifiers modifiers;
	int currentLevel = 1;
	bool gameOver = false;
	bool victory = false;

	std::mt19937 generator{std::random_device{}()};
	std::uniform_int_distribution<> directionIndex{0, 3};
	std::array<std::string, 4> directions = {"left", "right", "up", "down"};

	void logEvent(LogLevel level, const std::string& message) const {
		if (logger != nullptr) logger->log(level, message);
	}

	bool hasEnemies() const {
		return std::any_of(board.getRobots().begin(), board.getRobots().end(),
						   [](const Robot* robot) { return !robot->getAlly(); });
	}

	void removeDeadRobots() {
		std::vector<Robot*> robots = board.getRobots();
		for (Robot* robot : robots) {
			if (robot == mainRobot || robot->getHealth() > 0) continue;
			bool isEnemy = !robot->getAlly();
			int h = robot->getCoordH();
			int w = robot->getCoordW();
			board.removeRobot(robot);
			if (isEnemy) {
				logEvent(LogLevel::GameInfo, "Enemy destroyed at (" + std::to_string(h) + "," + std::to_string(w) + ")");
				int oldRank = mainRobot->getRank();
				mainRobot->gainExp(killExperience);
				if (mainRobot->getRank() > oldRank) {
					logEvent(LogLevel::GameInfo, "Player ranked up to rank " + std::to_string(mainRobot->getRank()));
				}
			}
		}
		if (modifiers.hasForbidAbilityUpgrades() && mainRobot->getAbilities().hasAll()) {
			mainRobot->setPendingAbilityChoices(0);
		}
	}

	void applyLevelData(LevelData&& level, std::unique_ptr<Robot> playerRobot) {
		board = std::move(level.board);
		factories = std::move(level.factories);
		playerRobot->setCoordH(level.playerStartH);
		playerRobot->setCoordW(level.playerStartW);
		mainRobot = playerRobot.get();
		board.addRobot(std::move(playerRobot));
		controller.bind(mainRobot, &board, modifiers, logger);
		controller.resetTurnState();
		updateVisibility();
	}

	void moveRobot(int movH, int movW, Robot* robot) {
		bool isPlayer = (robot == mainRobot);
		if (!robot->canMove()) {
			if (isPlayer) {
				controller.setMessage("Cannot move: Slow status");
				logEvent(LogLevel::GameError, "Player cannot move due to Slow status");
			}
			return;
		}
		if (robot->getVelocity() <= 0) {
			if (isPlayer) logEvent(LogLevel::GameError, "Player has no velocity left");
			return;
		}

		int nextH = robot->getCoordH() + movH;
		int nextW = robot->getCoordW() + movW;
		if (!board.isInside(nextH, nextW)) {
			if (isPlayer) {
				controller.setMessage("Cannot leave the board");
				logEvent(LogLevel::GameError, "Player attempted to move outside the board");
			}
			return;
		}

		Playpen* targetPen = board.board[nextH][nextW];
		Robot* otherRobot = board.getRobotAt(nextH, nextW);

		if (otherRobot != nullptr) {
			robot->meetRobot(otherRobot);
			logEvent(LogLevel::GameInfo, std::string(isPlayer ? "Player" : "Enemy") +
					 " interacted with robot at (" + std::to_string(nextH) + "," + std::to_string(nextW) + ")");
			return;
		}
		if (!targetPen->getPass()) {
			if (isPlayer) {
				controller.setMessage("Cell is impassable");
				logEvent(LogLevel::GameError, "Player tried to move onto impassable cell (" +
						 std::to_string(nextH) + "," + std::to_string(nextW) + ")");
			}
			return;
		}
		if (robot->getVelocity() - targetPen->getSlowdown() >= 0) {
			robot->setCoordH(nextH);
			robot->setCoordW(nextW);
			robot->setVelocity(robot->getVelocity() - targetPen->getSlowdown());
			targetPen->applyStatusesTo(*robot);
			logEvent(LogLevel::GameInfo, std::string(isPlayer ? "Player" : "Enemy") +
					 " moved to (" + std::to_string(nextH) + "," + std::to_string(nextW) + ")");
		} else if (isPlayer) {
			controller.setMessage("Not enough velocity for this cell");
			logEvent(LogLevel::GameError, "Player lacked velocity to enter (" +
					 std::to_string(nextH) + "," + std::to_string(nextW) + ")");
		}
	}

	void fork(const std::string& direction, Robot* robot) {
		if (direction == "left") moveRobot(0, -1, robot);
		else if (direction == "up") moveRobot(-1, 0, robot);
		else if (direction == "right") moveRobot(0, 1, robot);
		else if (direction == "down") moveRobot(1, 0, robot);
	}

	void applyRandomTurnStatusToPlayer() {
		if (!modifiers.hasRandomStatusEachTurn() || mainRobot->getHealth() <= 0) return;
		std::uniform_int_distribution<std::size_t> pick(0, randomTurnStatuses.size() - 1);
		StatusType chosen = randomTurnStatuses[pick(generator)];
		StatusCreator creator;
		mainRobot->addStatus(creator.create(chosen));
		logEvent(LogLevel::GameInfo, "Difficulty modifier applied status " +
				 creator.typeToName(chosen) + " to player");
	}

	void checkLevelProgress() {
		if (mainRobot->getHealth() <= 0) {
			gameOver = true;
			victory = false;
			logEvent(LogLevel::GameInfo, "Game over: player defeated on level " + std::to_string(currentLevel));
			return;
		}
		if (hasEnemies()) return;

		if (levelGenerator.hasLevel(currentLevel + 1)) {
			currentLevel++;
			std::unique_ptr<Robot> playerRobot = board.releaseRobot(mainRobot);
			playerRobot->prepareForNextLevel(!modifiers.hasKeepStatusesBetweenLevels());
			LevelData nextLevel = levelGenerator.generate(currentLevel, difficulty);
			applyLevelData(std::move(nextLevel), std::move(playerRobot));
			controller.setMessage("Reached level " + std::to_string(currentLevel));
			logEvent(LogLevel::GameInfo, "Advanced to level " + std::to_string(currentLevel));
		} else {
			gameOver = true;
			victory = true;
			logEvent(LogLevel::GameInfo, "Victory! All levels cleared");
		}
	}

	void playTurn(CommandType playerCommand) {
		int deltaH = 0;
		int deltaW = 0;
		if (controller.getDirection(playerCommand, deltaH, deltaW)) {
			moveRobot(deltaH, deltaW, mainRobot);
		} else if (playerCommand == CommandType::EndTurn) {
			logEvent(LogLevel::GameInfo, "Player skipped turn");
		}
		removeDeadRobots();

		if (mainRobot->getHealth() <= 0 || !hasEnemies()) {
			checkLevelProgress();
			return;
		}

		std::vector<Robot*> robots = board.getRobots();
		for (Robot* robot : robots) {
			if (robot == mainRobot || robot->getHealth() <= 0) continue;
			enemyBrain.useAbilities(*robot, board, logger);
			fork(directions[directionIndex(generator)], robot);
		}

		for (std::unique_ptr<Factory>& factory : factories) {
			factory->tick(board, logger);
		}

		for (Robot* robot : board.getRobots()) {
			robot->endTurn();
		}
		applyRandomTurnStatusToPlayer();
		controller.resetTurnState();
		removeDeadRobots();
		checkLevelProgress();
	}

public:
	explicit Game(LevelGenerator gen, ILogger* eventLogger = nullptr)
		: levelGenerator(std::move(gen)), logger(eventLogger) {}

	void startNewGame(Difficulty selectedDifficulty) {
		difficulty = selectedDifficulty;
		modifiers.rollForDifficulty(difficulty);
		currentLevel = 1;
		gameOver = false;
		victory = false;

		std::unique_ptr<Robot> player = std::make_unique<Robot>();
		player->addAbilityChoice();
		player->enableInventory();

		LevelData firstLevel = levelGenerator.generate(currentLevel, difficulty);
		applyLevelData(std::move(firstLevel), std::move(player));
		logEvent(LogLevel::ProgramInfo, "Started new game (difficulty: " +
				 modifiers.difficultyName(difficulty) + ", modifiers: " + modifiers.describe() + ")");
	}

	void restoreState(GameSnapshot&& snapshot) {
		if (snapshot.playerIndex < 0 ||
			static_cast<std::size_t>(snapshot.playerIndex) >= snapshot.board.getRobots().size()) {
			throw std::invalid_argument("Invalid player index in snapshot");
		}
		currentLevel = snapshot.currentLevel;
		difficulty = snapshot.difficulty;
		modifiers = snapshot.modifiers;
		board = std::move(snapshot.board);
		factories = std::move(snapshot.factories);
		mainRobot = board.getRobots()[snapshot.playerIndex];
		gameOver = (mainRobot->getHealth() <= 0);
		victory = false;

		controller.bind(mainRobot, &board, modifiers, logger);
		controller.setUsedAbilityThisTurn(snapshot.usedAbilityThisTurn);
		controller.setMessage("Game loaded");
		updateVisibility();
	}

	void processCommand(CommandType command) {
		if (gameOver || command == CommandType::None) return;
		CommandType turnCommand = controller.handleCommand(command);
		removeDeadRobots();
		if (turnCommand != CommandType::None) {
			playTurn(turnCommand);
		} else {
			checkLevelProgress();
		}
		if (!gameOver) updateVisibility();
	}

	void updateVisibility() {
		for (int i = 0; i < board.getH(); i++) {
			for (int j = 0; j < board.getW(); j++) {
				board.board[i][j]->setVisible(false);
			}
		}
		int r = mainRobot->getVisibilityRadius();
		int pH = mainRobot->getCoordH();
		int pW = mainRobot->getCoordW();
		for (int i = std::max(0, pH - r); i <= std::min(board.getH() - 1, pH + r); ++i) {
			for (int j = std::max(0, pW - r); j <= std::min(board.getW() - 1, pW + r); ++j) {
				board.board[i][j]->setVisible(true);
				board.board[i][j]->setExplored(true);
			}
		}
	}

	bool isGameOver() const { return gameOver; }
	bool isVictory() const { return victory; }
	bool canSaveOrLoad() const { return !gameOver; }

	const GameBoard& getBoard() const { return board; }
	const Robot* getPlayer() const { return mainRobot; }
	const PlayerController& getController() const { return controller; }
	const std::vector<std::unique_ptr<Factory>>& getFactories() const { return factories; }
	GameMode getMode() const { return levelGenerator.getMode(); }
	int getCurrentLevel() const { return currentLevel; }
	int getTotalLevels() const { return levelGenerator.getTotalLevels(); }
	Difficulty getDifficulty() const { return difficulty; }
	const GameModifiers& getModifiers() const { return modifiers; }
	bool hasUsedAbilityThisTurn() const { return controller.hasUsedAbilityThisTurn(); }
	void setMessage(const std::string& text) { controller.setMessage(text); }
};
