#include "persistence/SaveManager.h"
#include <fstream>
#include <stdexcept>
#include <utility>
#include "items/ItemCreator.h"
#include "statuses/StatusCreator.h"

bool SaveManager::save(const std::string& filePath,
					   GameMode mode,
					   int currentLevel,
					   int totalLevels,
					   Difficulty difficulty,
					   const GameModifiers& modifiers,
					   bool usedAbilityThisTurn,
					   const GameBoard& board,
					   const std::vector<std::unique_ptr<Factory>>& factories,
					   const Robot* player,
					   std::string& errorReason,
					   ILogger* logger) const {
	std::ofstream out(filePath);
	if (!out.is_open()) {
		errorReason = "Cannot open save file for writing: " + filePath;
		if (logger != nullptr) logger->log(LogLevel::ProgramError, errorReason);
		return false;
	}

	StatusCreator statusCreator;
	out << "ROBOT_SAVE_V1\n";
	out << static_cast<int>(mode) << " " << currentLevel << " " << totalLevels << " "
		<< static_cast<int>(difficulty) << " " << (usedAbilityThisTurn ? 1 : 0) << "\n";
	out << (modifiers.hasSingleAbilityPerTurn() ? 1 : 0) << " "
		<< (modifiers.hasRandomStatusEachTurn() ? 1 : 0) << " "
		<< (modifiers.hasKeepStatusesBetweenLevels() ? 1 : 0) << " "
		<< (modifiers.hasForbidAbilityUpgrades() ? 1 : 0) << "\n";

	out << board.getH() << " " << board.getW() << "\n";
	for (int i = 0; i < board.getH(); i++) {
		for (int j = 0; j < board.getW(); j++) {
			const Playpen* cell = board.board[i][j];
			out << (cell->getPass() ? 1 : 0) << " " << cell->getSlowdown() << " "
				<< (cell->getExplored() ? 1 : 0) << " " << (cell->getVisible() ? 1 : 0) << " "
				<< cell->getStatuses().size();
			for (StatusType st : cell->getStatuses()) {
				out << " " << statusCreator.typeToName(st);
			}
			out << "\n";
		}
	}

	out << factories.size() << "\n";
	for (const std::unique_ptr<Factory>& fac : factories) {
		out << fac->getStartH() << " " << fac->getStartW() << " "
			<< fac->getSpawnRate() << " " << fac->getTimer() << " " << fac->getEnemyRank() << "\n";
	}

	const std::vector<Robot*>& robots = board.getRobots();
	out << robots.size() << "\n";
	for (const Robot* r : robots) {
		out << (r == player ? 1 : 0) << " " << (r->getAlly() ? 1 : 0) << " "
			<< r->getCoordH() << " " << r->getCoordW() << " "
			<< r->getHealth() << " " << r->getMaxHealth() << " "
			<< r->getAttack() << " " << r->getEnergy() << " " << r->getMaxEnergy() << " "
			<< r->getExp() << " " << r->getRank() << " " << r->getExpNextRank() << " "
			<< r->getVelocity() << " " << r->getMaxVelocity() << " "
			<< r->getVisibilityRadius() << " " << r->getPendingAbilityChoices() << "\n";

		std::vector<std::pair<int, int>> learned;
		for (int a = 0; a < static_cast<int>(AbilityType::Count); a++) {
			AbilityType type = static_cast<AbilityType>(a);
			if (r->getAbilities().has(type)) {
				learned.push_back({a, r->getAbilities().get(type)->getUpgradeLevel()});
			}
		}
		out << learned.size();
		for (auto [typeIdx, level] : learned) out << " " << typeIdx << " " << level;
		out << "\n";

		std::vector<std::string> statuses = r->getStatuses().serializeEntries();
		out << statuses.size() << "\n";
		for (const std::string& entry : statuses) out << entry << "\n";

		const Inventory* inv = r->getInventory();
		if (inv == nullptr) {
			out << "0 0\n";
		} else {
			std::vector<ItemType> items = inv->getTypes();
			out << "1 " << items.size();
			for (ItemType it : items) out << " " << static_cast<int>(it);
			out << "\n";
		}
	}

	out << "END_SAVE\n";
	if (!out.good()) {
		errorReason = "Write error while saving to " + filePath;
		if (logger != nullptr) logger->log(LogLevel::ProgramError, errorReason);
		return false;
	}

	if (logger != nullptr) logger->log(LogLevel::ProgramInfo, "Game saved to " + filePath);
	return true;
}

bool SaveManager::load(const std::string& filePath,
					   GameSnapshot& outSnapshot,
					   std::string& errorReason,
					   ILogger* logger) const {
	if (logger != nullptr) logger->log(LogLevel::ProgramInfo, "Attempting to load game from " + filePath);

	std::ifstream in(filePath);
	if (!in.is_open()) {
		errorReason = "Save file not found: " + filePath;
		if (logger != nullptr) logger->log(LogLevel::ProgramError, errorReason);
		return false;
	}

	try {
		std::string magic;
		if (!(in >> magic) || magic != "ROBOT_SAVE_V1") {
			throw std::runtime_error("Invalid save file header");
		}

		int modeInt, currentLevel, totalLevels, diffInt, usedAbilityInt;
		if (!(in >> modeInt >> currentLevel >> totalLevels >> diffInt >> usedAbilityInt)) {
			throw std::runtime_error("Corrupted metadata");
		}
		if (modeInt < 0 || modeInt > static_cast<int>(GameMode::Endless) ||
			diffInt < 0 || diffInt > static_cast<int>(Difficulty::Hard) ||
			currentLevel < 1 || totalLevels < 0 || (usedAbilityInt != 0 && usedAbilityInt != 1)) {
			throw std::runtime_error("Metadata values out of range");
		}

		int m1, m2, m3, m4;
		if (!(in >> m1 >> m2 >> m3 >> m4)) throw std::runtime_error("Corrupted modifiers");

		GameSnapshot temp;
		temp.mode = static_cast<GameMode>(modeInt);
		temp.currentLevel = currentLevel;
		temp.totalLevels = totalLevels;
		temp.difficulty = static_cast<Difficulty>(diffInt);
		temp.usedAbilityThisTurn = (usedAbilityInt == 1);
		temp.modifiers = GameModifiers(m1 == 1, m2 == 1, m3 == 1, m4 == 1);

		int H, W;
		if (!(in >> H >> W)) throw std::runtime_error("Corrupted board size");
		temp.board = GameBoard(H, W);

		StatusCreator statusCreator;
		for (int i = 0; i < H; i++) {
			for (int j = 0; j < W; j++) {
				int passInt, slowdown, exploredInt, visibleInt;
				std::size_t statusCount;
				if (!(in >> passInt >> slowdown >> exploredInt >> visibleInt >> statusCount)) {
					throw std::runtime_error("Corrupted cell data");
				}
				Playpen* cell = temp.board.board[i][j];
				cell->setPass(passInt == 1);
				cell->setSlowdown(slowdown);
				cell->setExplored(exploredInt == 1);
				cell->setVisible(visibleInt == 1);
				for (std::size_t s = 0; s < statusCount; s++) {
					std::string statusName;
					StatusType type;
					if (!(in >> statusName) || !statusCreator.parseType(statusName, type)) {
						throw std::runtime_error("Invalid cell status");
					}
					cell->addStatus(type);
				}
			}
		}

		std::size_t factoryCount;
		if (!(in >> factoryCount) || factoryCount > 20) throw std::runtime_error("Invalid factory count");
		for (std::size_t f = 0; f < factoryCount; f++) {
			int fH, fW, rate, timer, rank;
			if (!(in >> fH >> fW >> rate >> timer >> rank)) throw std::runtime_error("Corrupted factory");
			std::unique_ptr<Factory> fac = std::make_unique<Factory>(fH, fW, rate, rank);
			fac->setTimer(timer);
			for (int i = fH; i <= fH + 1; i++) {
				for (int j = fW; j <= fW + 1; j++) {
					if (!temp.board.isInside(i, j)) throw std::runtime_error("Factory outside board");
					temp.board.board[i][j]->setFactory(fac.get());
				}
			}
			temp.factories.push_back(std::move(fac));
		}

		std::size_t robotCount;
		if (!(in >> robotCount) || robotCount == 0 || robotCount > 100) {
			throw std::runtime_error("Invalid robot count");
		}

		ItemCreator itemCreator;
		int foundPlayers = 0;
		for (std::size_t r = 0; r < robotCount; r++) {
			int isPlayer, allyInt, h, w, hp, maxHp, atk, en, maxEn, exp, rank, expNext, vel, maxVel, vis, pending;
			if (!(in >> isPlayer >> allyInt >> h >> w >> hp >> maxHp >> atk >> en >> maxEn >>
				  exp >> rank >> expNext >> vel >> maxVel >> vis >> pending)) {
				throw std::runtime_error("Corrupted robot stats");
			}
			if (hp < 0 || hp > maxHp) throw std::runtime_error("Invalid robot health");

			std::unique_ptr<Robot> robot = std::make_unique<Robot>();
			robot->setAlly(allyInt == 1);
			robot->setCoordH(h);
			robot->setCoordW(w);
			robot->setMaxHealth(maxHp);
			robot->setHealth(hp);
			robot->setAttack(atk);
			robot->setMaxEnergy(maxEn);
			robot->setEnergy(en);
			robot->setExp(exp);
			robot->setRank(rank);
			robot->setExpNextRank(expNext);
			robot->setMaxVelocity(maxVel);
			robot->setVelocity(vel);
			robot->setVisibilityRadius(vis);
			robot->setPendingAbilityChoices(pending);

			std::size_t abilityCount;
			if (!(in >> abilityCount) || abilityCount > static_cast<std::size_t>(AbilityType::Count)) {
				throw std::runtime_error("Invalid ability count");
			}
			for (std::size_t a = 0; a < abilityCount; a++) {
				int typeInt, upgradeLevel;
				if (!(in >> typeInt >> upgradeLevel) ||
					typeInt < 0 || typeInt >= static_cast<int>(AbilityType::Count) || upgradeLevel < 0 || upgradeLevel > 50) {
					throw std::runtime_error("Invalid ability entry");
				}
				AbilityType type = static_cast<AbilityType>(typeInt);
				robot->getAbilities().learn(type);
				for (int u = 0; u < upgradeLevel; u++) robot->getAbilities().upgrade(type);
			}

			std::size_t statusCount;
			if (!(in >> statusCount) || statusCount > 20) throw std::runtime_error("Invalid robot status count");
			for (std::size_t s = 0; s < statusCount; s++) {
				std::string sName;
				int p1, p2, freshInt;
				if (!(in >> sName >> p1 >> p2 >> freshInt)) throw std::runtime_error("Invalid robot status");
				robot->restoreStatus(statusCreator.createFromParams(sName, p1, p2), freshInt == 1);
			}

			int hasInv;
			std::size_t itemCount;
			if (!(in >> hasInv >> itemCount) || itemCount > Inventory::capacity) {
				throw std::runtime_error("Invalid inventory header");
			}
			if (hasInv == 1) {
				robot->enableInventory();
				for (std::size_t it = 0; it < itemCount; it++) {
					int itemInt;
					if (!(in >> itemInt) || itemInt < 0 || itemInt >= static_cast<int>(ItemType::Count)) {
						throw std::runtime_error("Invalid inventory item");
					}
					robot->getInventory()->add(itemCreator.create(static_cast<ItemType>(itemInt)));
				}
			}

			if (isPlayer == 1) {
				temp.playerIndex = static_cast<int>(r);
				foundPlayers++;
			}
			temp.board.addRobot(std::move(robot));
		}

		if (foundPlayers != 1) throw std::runtime_error("Save must contain exactly one player robot");

		std::string endMarker;
		if (!(in >> endMarker) || endMarker != "END_SAVE") {
			throw std::runtime_error("Missing END_SAVE marker");
		}

		outSnapshot = std::move(temp);
		if (logger != nullptr) logger->log(LogLevel::ProgramInfo, "Game loaded from " + filePath);
		return true;
	} catch (const std::exception& ex) {
		errorReason = std::string("Load failed: ") + ex.what();
		if (logger != nullptr) logger->log(LogLevel::ProgramError, errorReason);
		return false;
	}
}
