#include "visualization/CustomFileRenderStyle.h"
#include <cstdint>
#include <fstream>
#include <sstream>

CustomFileRenderStyle::CustomFileRenderStyle(ILogger* logger, const std::string& filePath) {
	setDefaults();
	loadFromFile(filePath, logger);
}

void CustomFileRenderStyle::setDefaults() {
	for (std::size_t m = 0; m < modeCount; m++) {
		styles[m][static_cast<std::size_t>(VisualEntity::PassCell)] = EntityAppearance('.', sf::Color(170, 170, 170));
		styles[m][static_cast<std::size_t>(VisualEntity::ImpassableCell)] = EntityAppearance('#', sf::Color(120, 120, 120));
		styles[m][static_cast<std::size_t>(VisualEntity::StatusCell)] = EntityAppearance('*', sf::Color(0, 200, 255));
		styles[m][static_cast<std::size_t>(VisualEntity::Player)] = EntityAppearance('@', sf::Color(0, 255, 100));
		styles[m][static_cast<std::size_t>(VisualEntity::Ally)] = EntityAppearance('A', sf::Color(100, 180, 255));
		styles[m][static_cast<std::size_t>(VisualEntity::Enemy)] = EntityAppearance('E', sf::Color(255, 70, 70));
		styles[m][static_cast<std::size_t>(VisualEntity::Factory)] = EntityAppearance('F', sf::Color(255, 180, 0));
		styles[m][static_cast<std::size_t>(VisualEntity::Fog)] = EntityAppearance('?', sf::Color(45, 45, 45));
	}
}

bool CustomFileRenderStyle::parseMode(const std::string& name, ViewMode& outMode) const {
	if (name == "Standard") { outMode = ViewMode::Standard; return true; }
	if (name == "Enemies") { outMode = ViewMode::Enemies; return true; }
	if (name == "Impassable") { outMode = ViewMode::Impassable; return true; }
	if (name == "StatusCells") { outMode = ViewMode::StatusCells; return true; }
	return false;
}

bool CustomFileRenderStyle::parseEntity(const std::string& name, VisualEntity& outEntity) const {
	if (name == "PassCell") { outEntity = VisualEntity::PassCell; return true; }
	if (name == "ImpassableCell") { outEntity = VisualEntity::ImpassableCell; return true; }
	if (name == "StatusCell") { outEntity = VisualEntity::StatusCell; return true; }
	if (name == "Player") { outEntity = VisualEntity::Player; return true; }
	if (name == "Ally") { outEntity = VisualEntity::Ally; return true; }
	if (name == "Enemy") { outEntity = VisualEntity::Enemy; return true; }
	if (name == "Factory") { outEntity = VisualEntity::Factory; return true; }
	if (name == "Fog") { outEntity = VisualEntity::Fog; return true; }
	return false;
}

void CustomFileRenderStyle::loadFromFile(const std::string& filePath, ILogger* logger) {
	std::ifstream in(filePath);
	if (!in.is_open()) {
		notice = "Visual config not found, using built-in symbols";
		if (logger != nullptr) logger->log(LogLevel::ProgramError, notice);
		return;
	}

	auto parsed = styles;
	std::string line;
	while (std::getline(in, line)) {
		if (line.empty() || line[0] == '#') continue;
		std::istringstream row(line);
		std::string modeName, entityName, glyphStr;
		int r, g, b;
		if (!(row >> modeName >> entityName >> glyphStr >> r >> g >> b) || glyphStr.size() != 1 ||
			r < 0 || r > 255 || g < 0 || g > 255 || b < 0 || b > 255) {
			notice = "Invalid visual_config.txt entry, using built-in symbols";
			if (logger != nullptr) logger->log(LogLevel::ProgramError, notice);
			return;
		}
		ViewMode mode;
		VisualEntity entity;
		if (!parseMode(modeName, mode) || !parseEntity(entityName, entity)) {
			notice = "Unknown mode/entity in visual_config.txt, using built-in symbols";
			if (logger != nullptr) logger->log(LogLevel::ProgramError, notice);
			return;
		}
		parsed[static_cast<std::size_t>(mode)][static_cast<std::size_t>(entity)] =
			EntityAppearance(glyphStr[0], sf::Color(static_cast<std::uint8_t>(r),
													static_cast<std::uint8_t>(g),
													static_cast<std::uint8_t>(b)));
	}
	styles = parsed;
	notice = "Custom visual style loaded from " + filePath;
	if (logger != nullptr) logger->log(LogLevel::ProgramInfo, notice);
}

VisualEntity CustomFileRenderStyle::resolveEntity(const GameBoard& gb, const Robot* player, int row, int col) const {
	const Playpen* cell = gb.board[row][col];
	if (!cell->getExplored()) return VisualEntity::Fog;
	if (cell->getVisible()) {
		Robot* robot = gb.getRobotAt(row, col);
		if (robot != nullptr) {
			if (robot == player) return VisualEntity::Player;
			return robot->getAlly() ? VisualEntity::Ally : VisualEntity::Enemy;
		}
	}
	if (cell->getFactory() != nullptr) return VisualEntity::Factory;
	if (!cell->getPass()) return VisualEntity::ImpassableCell;
	if (cell->getVisible() && !cell->getStatuses().empty()) return VisualEntity::StatusCell;
	return VisualEntity::PassCell;
}

void CustomFileRenderStyle::drawBoard(sf::RenderWindow& window, const GameBoard& gb, const Robot* player,
									  ViewMode viewMode, int cellSize, const sf::Font& font) {
	std::size_t modeIdx = static_cast<std::size_t>(viewMode);
	for (int i = 0; i < gb.getH(); i++) {
		for (int j = 0; j < gb.getW(); j++) {
			const Playpen* cell = gb.board[i][j];
			VisualEntity entity = resolveEntity(gb, player, i, j);
			const EntityAppearance& appearance = styles[modeIdx][static_cast<std::size_t>(entity)];

			sf::RectangleShape tile(sf::Vector2f(static_cast<float>(cellSize - 2), static_cast<float>(cellSize - 2)));
			tile.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + 1), static_cast<float>(i * cellSize + 1)));
			tile.setFillColor(cell->getVisible() ? sf::Color(28, 28, 34) : sf::Color(16, 16, 20));
			window.draw(tile);

			sf::Text glyph(font, std::string(1, appearance.getSymbol()), 32u);
			sf::Color tint = appearance.getColor();
			if (cell->getExplored() && !cell->getVisible() && viewMode != ViewMode::Impassable) {
				tint = sf::Color(static_cast<std::uint8_t>(tint.r / 2),
								 static_cast<std::uint8_t>(tint.g / 2),
								 static_cast<std::uint8_t>(tint.b / 2));
			}
			glyph.setFillColor(tint);
			glyph.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + cellSize / 3),
										   static_cast<float>(i * cellSize + cellSize / 6)));
			window.draw(glyph);

			if (cell->getVisible()) {
				Robot* r = gb.getRobotAt(i, j);
				if (r != nullptr) {
					float hpPercent = static_cast<float>(r->getHealth()) / static_cast<float>(r->getMaxHealth());
					sf::RectangleShape hpBg(sf::Vector2f(static_cast<float>(cellSize - 4), 4.0f));
					hpBg.setFillColor(sf::Color::Red);
					hpBg.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + 2), static_cast<float>(i * cellSize + 2)));
					sf::RectangleShape hpFg(sf::Vector2f(static_cast<float>(cellSize - 4) * hpPercent, 4.0f));
					hpFg.setFillColor(sf::Color::Green);
					hpFg.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + 2), static_cast<float>(i * cellSize + 2)));
					window.draw(hpBg);
					window.draw(hpFg);
				}
			}
		}
	}
}

std::string CustomFileRenderStyle::getStyleName() const { return "Custom (File Symbols)"; }
std::string CustomFileRenderStyle::getNotice() const { return notice; }
