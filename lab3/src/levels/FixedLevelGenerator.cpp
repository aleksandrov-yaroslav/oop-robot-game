#include "levels/FixedLevelGenerator.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "entities/EnemyCreator.h"
#include "levels/GameModifiers.h"
#include "statuses/StatusCreator.h"

FixedLevelGenerator::FixedLevelGenerator(const std::string& path) : filePath(path) {
	loadFile();
}

void FixedLevelGenerator::loadFile() {
	std::ifstream in(filePath);
	if (!in.is_open()) throw std::runtime_error("Cannot open levels file: " + filePath);

	std::string header;
	if (!(in >> header >> totalLevels) || header != "LEVEL_COUNT" || totalLevels <= 0) {
		throw std::runtime_error("Invalid LEVEL_COUNT header in " + filePath);
	}

	std::string line;
	std::getline(in, line);
	for (int idx = 0; idx < totalLevels; idx++) {
		while (std::getline(in, line) && line.empty()) {}
		if (line != "LEVEL") throw std::runtime_error("Expected LEVEL marker in " + filePath);

		std::string block;
		bool foundEnd = false;
		while (std::getline(in, line)) {
			if (line == "END_LEVEL") {
				foundEnd = true;
				break;
			}
			block += line + "\n";
		}
		if (!foundEnd) throw std::runtime_error("Missing END_LEVEL marker in " + filePath);
		rawLevelBlocks.push_back(block);
	}
}

GameMode FixedLevelGenerator::getMode() const { return GameMode::Fixed; }
int FixedLevelGenerator::getTotalLevels() const { return totalLevels; }
bool FixedLevelGenerator::hasLevel(int levelNumber) const { return levelNumber >= 1 && levelNumber <= totalLevels; }

LevelData FixedLevelGenerator::generate(int levelNumber, Difficulty difficulty) {
	if (!hasLevel(levelNumber)) throw std::out_of_range("Fixed level index out of range");

	std::istringstream in(rawLevelBlocks[levelNumber - 1]);
	int H = 0;
	int W = 0;
	if (!(in >> H >> W)) throw std::runtime_error("Invalid level size");

	LevelData level;
	level.board = GameBoard(H, W);

	for (int i = 0; i < H; i++) {
		std::string row;
		if (!(in >> row) || static_cast<int>(row.size()) != W) {
			throw std::runtime_error("Invalid map row in fixed level");
		}
		for (int j = 0; j < W; j++) {
			char ch = row[j];
			bool passable = (ch == '.' || ch == '~');
			level.board.board[i][j]->setPass(passable);
			level.board.board[i][j]->setSlowdown(ch == '~' ? 2 : (passable ? 1 : 0));
		}
	}

	GameModifiers helper;
	int rankBonus = helper.getEnemyRankBonus(difficulty);
	EnemyCreator enemyCreator;
	StatusCreator statusCreator;

	std::string tag;
	bool hasPlayer = false;
	while (in >> tag) {
		if (tag == "PLAYER") {
			if (!(in >> level.playerStartH >> level.playerStartW)) throw std::runtime_error("Invalid PLAYER line");
			if (!level.board.isInside(level.playerStartH, level.playerStartW) ||
				!level.board.board[level.playerStartH][level.playerStartW]->getPass()) {
				throw std::runtime_error("Player placed on invalid cell");
			}
			hasPlayer = true;
		} else if (tag == "FACTORY") {
			int fH, fW, rate;
			if (!(in >> fH >> fW >> rate)) throw std::runtime_error("Invalid FACTORY line");
			std::unique_ptr<Factory> factory = std::make_unique<Factory>(fH, fW, rate, 1 + rankBonus);
			for (int i = fH; i <= fH + 1; i++) {
				for (int j = fW; j <= fW + 1; j++) {
					if (!level.board.isInside(i, j)) throw std::runtime_error("Factory outside board");
					level.board.board[i][j]->setFactory(factory.get());
					level.board.board[i][j]->setPass(false);
				}
			}
			level.factories.push_back(std::move(factory));
		} else if (tag == "ENEMY") {
			int eH, eW, baseRank;
			if (!(in >> eH >> eW >> baseRank)) throw std::runtime_error("Invalid ENEMY line");
			level.board.addRobot(enemyCreator.create(eH, eW, baseRank + rankBonus));
		} else if (tag == "STATUS") {
			int sH, sW;
			std::string statusName;
			StatusType type;
			if (!(in >> sH >> sW >> statusName) || !level.board.isInside(sH, sW) ||
				!statusCreator.parseType(statusName, type)) {
				throw std::runtime_error("Invalid STATUS line");
			}
			level.board.board[sH][sW]->addStatus(type);
		} else {
			throw std::runtime_error("Unknown directive in level file: " + tag);
		}
	}

	if (!hasPlayer) throw std::runtime_error("Fixed level does not specify PLAYER");
	return level;
}
