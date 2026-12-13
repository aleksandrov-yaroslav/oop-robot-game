#include "entities/Factory.h"
#include <stdexcept>
#include <utility>
#include <vector>

Factory::Factory(int h, int w, int rate, int spawnRank)
	: startH(h), startW(w), spawnRate(rate), timer(rate), enemyRank(spawnRank) {
	if (rate <= 0 || spawnRank < 1) throw std::invalid_argument("Invalid factory parameters");
}

void Factory::tick(GameBoard& gb, ILogger* logger) {
	timer--;
	if (timer > 0) return;
	timer = spawnRate;

	std::vector<std::pair<int, int>> candidates;
	for (int i = startH - 1; i <= startH + 2; ++i) {
		for (int j = startW - 1; j <= startW + 2; ++j) {
			if (!gb.isInside(i, j)) continue;
			bool outsideFootprint = (i < startH || i > startH + 1 || j < startW || j > startW + 1);
			if (!outsideFootprint) continue;
			Playpen* cell = gb.board[i][j];
			if (cell->getPass() && gb.getRobotAt(i, j) == nullptr && cell->getFactory() == nullptr) {
				candidates.push_back({i, j});
			}
		}
	}

	if (candidates.empty()) return;
	std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
	auto [eH, eW] = candidates[pick(generator)];
	gb.addRobot(enemyCreator.create(eH, eW, enemyRank));
	if (logger != nullptr) {
		logger->log(LogLevel::GameInfo, "Factory spawned enemy (rank " + std::to_string(enemyRank) +
					") at (" + std::to_string(eH) + "," + std::to_string(eW) + ")");
	}
}

int Factory::getStartH() const { return startH; }
int Factory::getStartW() const { return startW; }
int Factory::getSpawnRate() const { return spawnRate; }
int Factory::getTimer() const { return timer; }

void Factory::setTimer(int newTimer) {
	if (newTimer < 0) throw std::invalid_argument("Negative factory timer");
	timer = newTimer;
}

int Factory::getEnemyRank() const { return enemyRank; }
