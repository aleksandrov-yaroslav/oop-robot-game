#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "logging/ILogger.h"
#include "visualization/IVisualizer.h"
#include "logging/LogLevel.h"

template <typename RenderStyle>
class GameVisualizer : public IVisualizer {
private:
	static constexpr unsigned int hudHeight = 166;
	static constexpr int hudLineHeight = 22;

	RenderStyle renderStyle;
	sf::Font font;
	unsigned int hudTop;
	int cellSize = 64;
	ViewMode viewMode = ViewMode::Standard;

	void drawHudLine(sf::RenderWindow& window, const std::string& line, int row, sf::Color color = sf::Color::White) {
		sf::Text text(font, line, 15u);
		text.setFillColor(color);
		text.setPosition(sf::Vector2f(8.0f, static_cast<float>(hudTop + 4 + row * hudLineHeight)));
		window.draw(text);
	}

	void drawCursor(sf::RenderWindow& window, const PlayerController& controller) {
		if (controller.getMode() != PlayerController::Mode::Targeting) return;
		sf::RectangleShape cursor(sf::Vector2f(static_cast<float>(cellSize), static_cast<float>(cellSize)));
		cursor.setFillColor(sf::Color::Transparent);
		cursor.setOutlineColor(sf::Color::Yellow);
		cursor.setOutlineThickness(3.0f);
		cursor.setPosition(sf::Vector2f(static_cast<float>(controller.getCursorW() * cellSize),
										static_cast<float>(controller.getCursorH() * cellSize)));
		window.draw(cursor);
	}

	std::string describeStats(const Robot& robot, int currentLevel, int totalLevels,
							  Difficulty difficulty, const GameModifiers& modifiers) const {
		std::string lvlStr = (totalLevels > 0)
			? (std::to_string(currentLevel) + "/" + std::to_string(totalLevels))
			: (std::to_string(currentLevel) + "/inf");
		return "LVL " + lvlStr
			+ "  HP " + std::to_string(robot.getHealth()) + "/" + std::to_string(robot.getMaxHealth())
			+ "  EN " + std::to_string(robot.getEnergy()) + "/" + std::to_string(robot.getMaxEnergy())
			+ "  ATK " + std::to_string(robot.getEffectiveAttack())
			+ "  RK " + std::to_string(robot.getRank())
			+ "  EXP " + std::to_string(robot.getExp()) + "/" + std::to_string(robot.getExpNextRank())
			+ "  [" + modifiers.difficultyName(difficulty) + "]";
	}

	std::string describeAbilities(const Robot& robot) const {
		std::string line;
		for (int i = 0; i < static_cast<int>(AbilityType::Count); i++) {
			AbilityType type = static_cast<AbilityType>(i);
			std::string name = robot.getAbilities().getName(type);
			line += "[" + std::to_string(i + 1) + "] ";
			if (robot.getAbilities().has(type)) {
				line += name + " c" + std::to_string(robot.getAbilities().get(type)->getEnergyCost()) + "  ";
			} else {
				line += "(" + name + ")  ";
			}
		}
		return line;
	}

	std::string describeInventory(const Robot& robot) const {
		std::string line = "ITEMS:";
		const Inventory* inventory = robot.getInventory();
		if (inventory == nullptr || inventory->size() == 0) return line + " none";
		int firstItemKey = static_cast<int>(AbilityType::Count) + 1;
		std::vector<std::string> names = inventory->getNames();
		for (std::size_t i = 0; i < names.size(); i++) {
			line += " [" + std::to_string(firstItemKey + static_cast<int>(i)) + "] " + names[i];
		}
		return line;
	}

	std::string describeStatuses(const Robot& robot, const GameModifiers& modifiers) const {
		std::string line = "STATUS:";
		std::vector<std::string> names = robot.getStatuses().getNames();
		if (names.empty()) line += " none";
		for (const std::string& name : names) line += " " + name;
		line += "   | MODS: " + modifiers.describe();
		return line;
	}

	std::string describeViewMode() const {
		switch (viewMode) {
			case ViewMode::Enemies: return "Enemies";
			case ViewMode::Impassable: return "Impassable";
			case ViewMode::StatusCells: return "Status cells";
			default: return "Standard";
		}
	}

	std::string describePrompt(const PlayerController& controller) const {
		switch (controller.getMode()) {
			case PlayerController::Mode::ChoosingAbility: return "LEVEL UP: press 1-4 to learn or upgrade an ability";
			case PlayerController::Mode::Targeting: return "Arrows: move cursor   Enter: confirm   Esc: cancel";
			default: return "Move/Space/1-8  Tab: view [" + describeViewMode() + "]  F5: Save  F9: Load  M: Menu";
		}
	}

	std::string flagText(int mask, LogLevel level) const {
		return (mask & static_cast<int>(level)) ? "ON" : "OFF";
	}

public:
	explicit GameVisualizer(unsigned int boardAreaHeight, ILogger* logger = nullptr)
		: renderStyle(logger), hudTop(boardAreaHeight) {
		(void)font.openFromFile("assets/arial.ttf");
	}

	void cycleViewMode() override {
		viewMode = static_cast<ViewMode>((static_cast<int>(viewMode) + 1) % static_cast<int>(ViewMode::Count));
	}

	ViewMode getViewMode() const override { return viewMode; }
	std::string getStyleName() const override { return renderStyle.getStyleName(); }
	std::string getStyleNotice() const override { return renderStyle.getNotice(); }

	void drawGame(sf::RenderWindow& window,
				  const GameBoard& board,
				  const Robot* player,
				  const PlayerController& controller,
				  int currentLevel,
				  int totalLevels,
				  Difficulty difficulty,
				  const GameModifiers& modifiers) override {
		window.clear(sf::Color::Black);
		renderStyle.drawBoard(window, board, player, viewMode, cellSize, font);
		drawCursor(window, controller);

		sf::RectangleShape background(sf::Vector2f(static_cast<float>(window.getSize().x), static_cast<float>(hudHeight)));
		background.setFillColor(sf::Color(30, 30, 30));
		background.setPosition(sf::Vector2f(0.0f, static_cast<float>(hudTop)));
		window.draw(background);

		drawHudLine(window, describeStats(*player, currentLevel, totalLevels, difficulty, modifiers), 0);
		drawHudLine(window, describeAbilities(*player), 1);
		drawHudLine(window, describeInventory(*player), 2);
		drawHudLine(window, describeStatuses(*player, modifiers), 3);
		drawHudLine(window, describePrompt(controller), 4, sf::Color(200, 220, 255));
		drawHudLine(window, controller.getMessage(), 5, sf::Color(255, 230, 120));
		window.display();
	}

	void drawMenu(sf::RenderWindow& window,
				  Difficulty difficulty,
				  const std::string& visualStyleName,
				  const std::string& logSinkName,
				  int logMask,
				  const std::string& statusNotice) override {
		window.clear(sf::Color(20, 22, 28));
		GameModifiers helper;

		auto drawRow = [&](const std::string& textStr, float y, unsigned int size, sf::Color color) {
			sf::Text text(font, textStr, size);
			text.setFillColor(color);
			text.setPosition(sf::Vector2f(50.0f, y));
			window.draw(text);
		};

		drawRow("ROBOT STRATEGY GAME", 50.0f, 34u, sf::Color(100, 220, 255));
		drawRow("[1] New Game: Fixed Levels (levels.txt)", 130.0f, 20u, sf::Color::White);
		drawRow("[2] New Game: Random Levels (3 levels)", 165.0f, 20u, sf::Color::White);
		drawRow("[3] New Game: Endless Mode", 200.0f, 20u, sf::Color::White);
		drawRow("[4] Load Saved Game (savegame.txt)", 235.0f, 20u, sf::Color(150, 255, 150));

		drawRow("[D] Difficulty: " + helper.difficultyName(difficulty), 305.0f, 18u, sf::Color(255, 210, 100));
		drawRow("[V] Visualizer: " + visualStyleName, 340.0f, 18u, sf::Color(255, 210, 100));
		drawRow("[L] Log Output: " + logSinkName, 375.0f, 18u, sf::Color(255, 210, 100));

		drawRow("Logging levels (toggle any combination):", 435.0f, 18u, sf::Color(180, 180, 200));
		drawRow("[F1] Program Info:  " + flagText(logMask, LogLevel::ProgramInfo), 470.0f, 16u, sf::Color::White);
		drawRow("[F2] Game Info:     " + flagText(logMask, LogLevel::GameInfo), 498.0f, 16u, sf::Color::White);
		drawRow("[F3] Program Error: " + flagText(logMask, LogLevel::ProgramError), 526.0f, 16u, sf::Color::White);
		drawRow("[F4] Game Error:    " + flagText(logMask, LogLevel::GameError), 554.0f, 16u, sf::Color::White);

		drawRow("[Esc] Exit", 620.0f, 18u, sf::Color(200, 130, 130));
		drawRow(statusNotice, 680.0f, 16u, sf::Color(255, 220, 120));
		window.display();
	}

	void drawEndScreen(sf::RenderWindow& window, bool isWin, int reachedLevel) override {
		window.clear(sf::Color::Black);
		std::string titleStr = isWin ? "VICTORY!" : "DEFEAT!";
		sf::Text title(font, titleStr, 54u);
		title.setFillColor(isWin ? sf::Color::Green : sf::Color::Red);
		title.setPosition(sf::Vector2f(240.0f, 280.0f));
		window.draw(title);

		sf::Text info(font, "Reached level: " + std::to_string(reachedLevel) + "   (Press Enter or Esc for menu)", 20u);
		info.setFillColor(sf::Color::White);
		info.setPosition(sf::Vector2f(150.0f, 380.0f));
		window.draw(info);
		window.display();
	}
};
