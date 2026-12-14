#pragma once
#include <memory>
#include <vector>
#include "entities/Playpen.h"
#include "entities/Robot.h"

class GameBoard {
public:
	static constexpr int minBoardSize = 5;
	static constexpr int maxBoardSize = 25;

private:
	int H = 0;
	int W = 0;
	std::vector<std::vector<std::unique_ptr<Playpen>>> cells;
	std::vector<std::unique_ptr<Robot>> ownedRobots;
	std::vector<Robot*> robotViews;

public:
	std::vector<std::vector<Playpen*>> board;

	GameBoard() = default;
	GameBoard(int height, int width);
	GameBoard(GameBoard&& other) noexcept = default;
	GameBoard& operator=(GameBoard&& other) noexcept = default;
	GameBoard(const GameBoard&) = delete;
	GameBoard& operator=(const GameBoard&) = delete;

	int getH() const;
	int getW() const;

	bool isInside(int h, int w) const;
	int getDistance(int h1, int w1, int h2, int w2) const;

	void addRobot(std::unique_ptr<Robot> robot);
	std::unique_ptr<Robot> releaseRobot(Robot* robot);
	void removeRobot(Robot* robot);
	Robot* getRobotAt(int h, int w) const;
	const std::vector<Robot*>& getRobots() const;
};
