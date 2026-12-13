#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <SFML/Graphics.hpp>
#include "visualization/EntityAppearance.h"
#include "entities/GameBoard.h"
#include "logging/ILogger.h"
#include "entities/Robot.h"
#include "visualization/ViewMode.h"
#include "visualization/VisualEntity.h"

class CustomFileRenderStyle {
private:
	static constexpr std::size_t modeCount = static_cast<std::size_t>(ViewMode::Count);
	static constexpr std::size_t entityCount = static_cast<std::size_t>(VisualEntity::Count);

	std::array<std::array<EntityAppearance, entityCount>, modeCount> styles;
	std::string notice;

	void setDefaults();
	bool parseMode(const std::string& name, ViewMode& outMode) const;
	bool parseEntity(const std::string& name, VisualEntity& outEntity) const;
	void loadFromFile(const std::string& filePath, ILogger* logger);
	VisualEntity resolveEntity(const GameBoard& gb, const Robot* player, int row, int col) const;

public:
	explicit CustomFileRenderStyle(ILogger* logger = nullptr, const std::string& filePath = "config/visual_config.txt");
	void drawBoard(sf::RenderWindow& window, const GameBoard& gb, const Robot* player,
				   ViewMode viewMode, int cellSize, const sf::Font& font);
	std::string getStyleName() const;
	std::string getNotice() const;
};
