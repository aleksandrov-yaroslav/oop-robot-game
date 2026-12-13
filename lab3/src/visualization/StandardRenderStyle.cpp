#include "visualization/StandardRenderStyle.h"
#include "entities/Factory.h"

namespace {
const sf::Color enemyHighlightColor(255, 0, 0, 110);
const sf::Color impassableHighlightColor(255, 140, 0, 130);
const sf::Color statusCellHighlightColor(0, 200, 255, 110);
}  // namespace

StandardRenderStyle::StandardRenderStyle(ILogger*) {
	bool ok = passCellTex.loadFromFile("assets/passCell.png")
		   && notPassCellTex.loadFromFile("assets/notPassCell.png")
		   && playerTex.loadFromFile("assets/playerRobot.png")
		   && allyTex.loadFromFile("assets/allyRobot.png")
		   && enemyTex.loadFromFile("assets/enemyRobot.png")
		   && factoryTex.loadFromFile("assets/factoryBuilding.png");
	texturesLoaded = ok;
}

std::string StandardRenderStyle::getStyleName() const { return "Standard (Sprites)"; }
std::string StandardRenderStyle::getNotice() const { return texturesLoaded ? "" : "Some sprite textures missing"; }

void StandardRenderStyle::drawBoard(sf::RenderWindow& window, const GameBoard& gb, const Robot* player,
									ViewMode viewMode, int cellSize, const sf::Font&) {
	drawCells(window, gb, cellSize);
	drawRobots(window, gb, player, cellSize);
	drawFactories(window, gb, cellSize);
	drawHighlights(window, gb, viewMode, cellSize);
}

void StandardRenderStyle::drawCells(sf::RenderWindow& window, const GameBoard& gb, int cellSize) {
	for (int i = 0; i < gb.getH(); i++) {
		for (int j = 0; j < gb.getW(); j++) {
			Playpen* cell = gb.board[i][j];
			if (!cell->getExplored()) continue;

			if (texturesLoaded) {
				sf::Sprite sprite(cell->getPass() ? passCellTex : notPassCellTex);
				sprite.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));
				if (cell->getPass()) {
					int sd = cell->getSlowdown();
					if (!cell->getVisible()) sprite.setColor(sf::Color(100 - sd * 10, 100 - sd * 10, 100));
					else sprite.setColor(sf::Color(255 - sd * 30, 255 - sd * 30, 255));
				}
				window.draw(sprite);
			} else {
				sf::RectangleShape rect(sf::Vector2f(static_cast<float>(cellSize - 2), static_cast<float>(cellSize - 2)));
				rect.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + 1), static_cast<float>(i * cellSize + 1)));
				rect.setFillColor(cell->getPass() ? sf::Color(80, 90, 100) : sf::Color(40, 40, 40));
				window.draw(rect);
			}
		}
	}
}

void StandardRenderStyle::drawRobots(sf::RenderWindow& window, const GameBoard& gb, const Robot* player, int cellSize) {
	for (Robot* r : gb.getRobots()) {
		int i = r->getCoordH();
		int j = r->getCoordW();
		if (!gb.board[i][j]->getVisible()) continue;

		if (texturesLoaded) {
			const sf::Texture& texture = (r == player) ? playerTex : (r->getAlly() ? allyTex : enemyTex);
			sf::Sprite sprite(texture);
			sprite.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));
			window.draw(sprite);
		} else {
			sf::CircleShape dot(static_cast<float>(cellSize) * 0.35f);
			dot.setPosition(sf::Vector2f(static_cast<float>(j * cellSize + 10), static_cast<float>(i * cellSize + 10)));
			dot.setFillColor((r == player) ? sf::Color::Green : (r->getAlly() ? sf::Color::Blue : sf::Color::Red));
			window.draw(dot);
		}

		float hpPercent = static_cast<float>(r->getHealth()) / static_cast<float>(r->getMaxHealth());
		sf::RectangleShape hpBg(sf::Vector2f(static_cast<float>(cellSize), 5.0f));
		hpBg.setFillColor(sf::Color::Red);
		hpBg.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));

		sf::RectangleShape hpFg(sf::Vector2f(static_cast<float>(cellSize) * hpPercent, 5.0f));
		hpFg.setFillColor(sf::Color::Green);
		hpFg.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));

		window.draw(hpBg);
		window.draw(hpFg);
	}
}

void StandardRenderStyle::drawFactories(sf::RenderWindow& window, const GameBoard& gb, int cellSize) {
	for (int i = 0; i < gb.getH(); i++) {
		for (int j = 0; j < gb.getW(); j++) {
			Playpen* cell = gb.board[i][j];
			if (!cell->getExplored() || cell->getFactory() == nullptr) continue;

			Factory* f = cell->getFactory();
			if (i == f->getStartH() && j == f->getStartW()) {
				sf::Vector2u texSize = factoryTex.getSize();
				if (texturesLoaded && texSize.x > 0 && texSize.y > 0) {
					sf::Sprite facSprite(factoryTex);
					facSprite.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));
					facSprite.setScale(sf::Vector2f(static_cast<float>(cellSize * 2) / static_cast<float>(texSize.x),
													static_cast<float>(cellSize * 2) / static_cast<float>(texSize.y)));
					if (!cell->getVisible()) facSprite.setColor(sf::Color(100, 100, 100));
					window.draw(facSprite);
				} else {
					sf::RectangleShape box(sf::Vector2f(static_cast<float>(cellSize * 2), static_cast<float>(cellSize * 2)));
					box.setPosition(sf::Vector2f(static_cast<float>(j * cellSize), static_cast<float>(i * cellSize)));
					box.setFillColor(sf::Color(180, 120, 40));
					window.draw(box);
				}
			}
		}
	}
}

void StandardRenderStyle::drawHighlights(sf::RenderWindow& window, const GameBoard& gb, ViewMode viewMode, int cellSize) {
	switch (viewMode) {
		case ViewMode::Enemies:
			highlightEnemies(window, gb, cellSize);
			break;
		case ViewMode::Impassable:
			highlightCells(window, gb, impassableHighlightColor,
						   [](const Playpen& cell) { return cell.getExplored() && !cell.getPass(); }, cellSize);
			break;
		case ViewMode::StatusCells:
			highlightCells(window, gb, statusCellHighlightColor,
						   [](const Playpen& cell) { return cell.getVisible() && !cell.getStatuses().empty(); }, cellSize);
			break;
		default:
			break;
	}
}

void StandardRenderStyle::highlightCell(sf::RenderWindow& window, int row, int column, const sf::Color& color, int cellSize) {
	sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(cellSize), static_cast<float>(cellSize)));
	overlay.setFillColor(color);
	overlay.setPosition(sf::Vector2f(static_cast<float>(column * cellSize), static_cast<float>(row * cellSize)));
	window.draw(overlay);
}

void StandardRenderStyle::highlightCells(sf::RenderWindow& window, const GameBoard& gb, const sf::Color& color,
										 const std::function<bool(const Playpen&)>& isHighlighted, int cellSize) {
	for (int i = 0; i < gb.getH(); i++) {
		for (int j = 0; j < gb.getW(); j++) {
			if (isHighlighted(*gb.board[i][j])) highlightCell(window, i, j, color, cellSize);
		}
	}
}

void StandardRenderStyle::highlightEnemies(sf::RenderWindow& window, const GameBoard& gb, int cellSize) {
	for (Robot* robot : gb.getRobots()) {
		bool isVisibleEnemy = !robot->getAlly() && gb.board[robot->getCoordH()][robot->getCoordW()]->getVisible();
		if (isVisibleEnemy) highlightCell(window, robot->getCoordH(), robot->getCoordW(), enemyHighlightColor, cellSize);
	}
}
