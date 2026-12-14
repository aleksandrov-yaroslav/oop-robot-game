#include "levels/BoardGenerator.h"
#include <algorithm>
#include "levels/GameModifiers.h"

int BoardGenerator::rollStatusCount(int levelNumber) {
	int extraRisk = std::min(40, (levelNumber - 1) * 10);
	int noChance = std::max(20, baseNoStatusChance - extraRisk);
	int oneChance = baseOneStatusChance;

	std::uniform_int_distribution<> percent(0, 99);
	int roll = percent(generator);
	if (roll < noChance) return 0;
	if (roll < noChance + oneChance) return 1;
	return 2;
}

void BoardGenerator::addRandomStatuses(Playpen& cell, int levelNumber) {
	std::uniform_int_distribution<std::size_t> typeIndex(0, cellStatusTypes.size() - 1);
	int count = rollStatusCount(levelNumber);
	for (int k = 0; k < count; k++) {
		cell.addStatus(cellStatusTypes[typeIndex(generator)]);
	}
}

GameBoard BoardGenerator::generate(int minSize, int maxSize, int levelNumber) {
	std::uniform_int_distribution<> sizeDist(minSize, maxSize);
	int H = sizeDist(generator);
	int W = sizeDist(generator);

	GameBoard gb(H, W);
	std::uniform_int_distribution<> slowdownDist(1, 2);

	for (int i = 0; i < H; i++) {
		for (int j = 0; j < W; j++) {
			bool isPassable = !(i == 0 || i == H - 1 || j == 0 || j == W - 1);
			gb.board[i][j]->setPass(isPassable);
			gb.board[i][j]->setSlowdown(isPassable ? slowdownDist(generator) : 0);
			if (isPassable) addRandomStatuses(*gb.board[i][j], levelNumber);
		}
	}
	return gb;
}

LevelData BoardGenerator::generateLevel(int levelNumber, Difficulty difficulty) {
	LevelData level;
	level.board = generate(8, 12, levelNumber);
	level.playerStartH = 1;
	level.playerStartW = 1;
	level.board.board[1][1]->setPass(true);
	level.board.board[1][1]->clearStatuses();

	GameModifiers helper;
	int enemyRank = 1 + (levelNumber - 1) + helper.getEnemyRankBonus(difficulty);
	int spawnRate = std::max(3, 6 - (levelNumber - 1));

	int facH = 2;
	int facW = 2;
	std::unique_ptr<Factory> factory = std::make_unique<Factory>(facH, facW, spawnRate, enemyRank);
	for (int i = facH; i <= facH + 1; i++) {
		for (int j = facW; j <= facW + 1; j++) {
			level.board.board[i][j]->setFactory(factory.get());
			level.board.board[i][j]->setPass(false);
			level.board.board[i][j]->clearStatuses();
		}
	}
	level.factories.push_back(std::move(factory));

	int enemyCount = std::min(7, 2 + (levelNumber - 1));
	std::uniform_int_distribution<> coordHDist(1, level.board.getH() - 2);
	std::uniform_int_distribution<> coordWDist(1, level.board.getW() - 2);

	int spawned = 0;
	for (int attempts = 0; attempts < 100 && spawned < enemyCount; attempts++) {
		int eH = coordHDist(generator);
		int eW = coordWDist(generator);
		bool nearPlayer = (eH == level.playerStartH && eW == level.playerStartW);
		if (nearPlayer) continue;
		Playpen* cell = level.board.board[eH][eW];
		if (cell->getPass() && cell->getFactory() == nullptr && level.board.getRobotAt(eH, eW) == nullptr) {
			level.board.addRobot(enemyCreator.create(eH, eW, enemyRank));
			spawned++;
		}
	}
	return level;
}
