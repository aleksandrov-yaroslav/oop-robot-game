#include "entities/GameBoard.h"
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <stdexcept>

GameBoard::GameBoard(int height, int width) : H(height), W(width) {
	if (height < minBoardSize || height > maxBoardSize || width < minBoardSize || width > maxBoardSize) {
		throw std::invalid_argument("Board dimensions are out of allowed bounds");
	}
	cells.resize(H);
	board.resize(H);
	for (int i = 0; i < H; i++) {
		cells[i].resize(W);
		board[i].resize(W);
		for (int j = 0; j < W; j++) {
			cells[i][j] = std::make_unique<Playpen>(true);
			board[i][j] = cells[i][j].get();
		}
	}
}

int GameBoard::getH() const { return H; }
int GameBoard::getW() const { return W; }

bool GameBoard::isInside(int h, int w) const { return h >= 0 && h < H && w >= 0 && w < W; }

int GameBoard::getDistance(int h1, int w1, int h2, int w2) const {
	return std::max(std::abs(h1 - h2), std::abs(w1 - w2));
}

void GameBoard::addRobot(std::unique_ptr<Robot> robot) {
	if (robot == nullptr) throw std::invalid_argument("Null robot");
	int h = robot->getCoordH();
	int w = robot->getCoordW();
	if (!isInside(h, w) || !board[h][w]->getPass()) {
		throw std::invalid_argument("Robot is outside the board or on an impassable cell");
	}
	if (getRobotAt(h, w) != nullptr) throw std::invalid_argument("Cell is already occupied");
	Robot* rawPtr = robot.get();
	ownedRobots.push_back(std::move(robot));
	robotViews.push_back(rawPtr);
}

std::unique_ptr<Robot> GameBoard::releaseRobot(Robot* robot) {
	for (std::size_t i = 0; i < ownedRobots.size(); i++) {
		if (ownedRobots[i].get() == robot) {
			std::unique_ptr<Robot> extracted = std::move(ownedRobots[i]);
			ownedRobots.erase(ownedRobots.begin() + static_cast<std::ptrdiff_t>(i));
			robotViews.erase(robotViews.begin() + static_cast<std::ptrdiff_t>(i));
			return extracted;
		}
	}
	throw std::logic_error("Releasing a robot that is not on the board");
}

void GameBoard::removeRobot(Robot* robot) {
	(void)releaseRobot(robot);
}

Robot* GameBoard::getRobotAt(int h, int w) const {
	for (Robot* robot : robotViews) {
		if (robot->getCoordH() == h && robot->getCoordW() == w) return robot;
	}
	return nullptr;
}

const std::vector<Robot*>& GameBoard::getRobots() const { return robotViews; }
