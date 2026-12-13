#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>

#include "abilities/AbilitySet.h"
#include "abilities/AreaStrike.h"
#include "abilities/HealAbility.h"
#include "abilities/RangedStrike.h"
#include "abilities/TeleportAbility.h"
#include "core/Game.h"
#include "core/GameSnapshot.h"
#include "core/PlayerController.h"
#include "entities/EnemyBrain.h"
#include "entities/EnemyCreator.h"
#include "entities/Factory.h"
#include "entities/GameBoard.h"
#include "entities/Playpen.h"
#include "entities/Robot.h"
#include "input/InputHandler.h"
#include "input/KeyConfig.h"
#include "items/AttackBoostItem.h"
#include "items/EnergyCell.h"
#include "items/HealthPotion.h"
#include "items/Inventory.h"
#include "items/ItemCreator.h"
#include "levels/BoardGenerator.h"
#include "levels/EndlessLevelGenerator.h"
#include "levels/FixedLevelGenerator.h"
#include "levels/GameModifiers.h"
#include "levels/RandomLevelGenerator.h"
#include "logging/EventLogger.h"
#include "logging/SingleFileSink.h"
#include "logging/SplitFileSink.h"
#include "persistence/SaveManager.h"
#include "statuses/AttackBoostStatus.h"
#include "statuses/BurningStatus.h"
#include "statuses/ItemPickupStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"
#include "statuses/StatusCreator.h"
#include "visualization/CustomFileRenderStyle.h"
#include "visualization/GameVisualizer.h"
#include "visualization/StandardRenderStyle.h"

#define CHECK(cond, desc) \
	if (cond) { ++passed; std::cout << "[OK]   " << desc << "\n"; } \
	else { ++failed; std::cout << "[FAIL] " << desc << "\n"; }

#define CHECK_THROWS(expr, desc) \
	{ bool thrown = false; try { expr; } catch (const std::exception&) { thrown = true; } \
	CHECK(thrown, desc) }

namespace {
void writeFile(const std::string& path, const std::string& content) {
	std::ofstream out(path);
	out << content;
}

std::string readFile(const std::string& path) {
	std::ifstream in(path);
	return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
}  // namespace

int main() {
	int passed = 0;
	int failed = 0;

	std::cout << "--- Robot ---\n";
	{
		Robot r;
		CHECK(r.getHealth() == 100 && r.getMaxHealth() == 100 && r.getRank() == 1, "Начальные характеристики робота корректны");
		r.takeDamage(35);
		CHECK(r.getHealth() == 65, "Получение урона уменьшает здоровье");
		r.takeDamage(200);
		CHECK(r.getHealth() == 0, "Здоровье не опускается ниже 0");
		r.heal(500);
		CHECK(r.getHealth() == 100, "Лечение не превышает максимум здоровья");
		CHECK_THROWS(r.setMaxHealth(0), "Недопустимое максимальное здоровье вызывает исключение");
		CHECK_THROWS(r.setAttack(-1), "Отрицательная атака вызывает исключение");
		CHECK_THROWS(r.setEnergy(-5), "Отрицательная энергия вызывает исключение");
		CHECK_THROWS(r.setEnergy(200), "Энергия выше максимума вызывает исключение");
		CHECK_THROWS(r.takeDamage(-10), "Отрицательный урон вызывает исключение");
		CHECK_THROWS(r.heal(-5), "Отрицательное лечение вызывает исключение");

		r.setEnergy(30);
		CHECK(r.spendEnergy(20) && r.getEnergy() == 10, "Расход энергии при достаточном запасе");
		CHECK(!r.spendEnergy(25) && r.getEnergy() == 10, "Недостаток энергии не тратит её");
		r.restoreEnergy(200);
		CHECK(r.getEnergy() == r.getMaxEnergy(), "Восстановление энергии ограничено максимумом");

		r.gainExp(120);
		CHECK(r.getRank() == 2 && r.getExp() == 20 && r.getPendingAbilityChoices() == 1, "Повышение ранга при наборе опыта и сохранение остатка");
		CHECK(r.getMaxHealth() == 110 && r.getAttack() == 25 && r.getMaxEnergy() == 110, "Повышение ранга увеличивает характеристики");

		Robot enemy;
		enemy.setAlly(false);
		r.meetRobot(&enemy);
		CHECK(enemy.getHealth() == 75, "Столкновение с врагом наносит эффективную атаку");
		Robot ally;
		ally.setAlly(true);
		ally.setHealth(40);
		r.setEnergy(25);
		r.meetRobot(&ally);
		CHECK(ally.getHealth() == 65, "Столкновение с союзником лечит его");

		r.addStatus(std::make_unique<SlowStatus>(2));
		r.prepareForNextLevel(true);
		CHECK(r.getEnergy() == 0 && !r.getStatuses().has(StatusType::Slow), "prepareForNextLevel сбрасывает энергию и снимает статусы");
		r.addStatus(std::make_unique<SlowStatus>(2));
		r.prepareForNextLevel(false);
		CHECK(r.getStatuses().has(StatusType::Slow), "prepareForNextLevel(false) сохраняет статусы");

		Robot scaled;
		scaled.scaleToRank(3);
		CHECK(scaled.getRank() == 3 && scaled.getMaxHealth() == 130 && scaled.getAttack() == 30, "scaleToRank корректно усиливает врага");
	}

	std::cout << "--- Playpen и GameBoard ---\n";
	{
		CHECK_THROWS(GameBoard(4, 8), "Поле меньше минимального размера не создаётся");
		CHECK_THROWS(GameBoard(8, 26), "Поле больше максимального размера не создаётся");
		GameBoard gb(8, 10);
		CHECK(gb.getH() == 8 && gb.getW() == 10, "Размеры поля сохраняются");
		CHECK(gb.isInside(0, 0) && gb.isInside(7, 9) && !gb.isInside(-1, 0) && !gb.isInside(8, 0), "Проверка границ поля");
		CHECK(gb.getDistance(1, 1, 4, 3) == 3, "Расстояние Чебышёва вычисляется верно");

		gb.board[0][0]->setPass(false);
		auto badRobot = std::make_unique<Robot>();
		badRobot->setCoordH(0);
		badRobot->setCoordW(0);
		CHECK_THROWS(gb.addRobot(std::move(badRobot)), "Нельзя добавить робота на непроходимую клетку");

		auto p1 = std::make_unique<Robot>();
		p1->setCoordH(2);
		p1->setCoordW(3);
		Robot* p1Raw = p1.get();
		gb.addRobot(std::move(p1));
		CHECK(gb.getRobotAt(2, 3) == p1Raw && gb.getRobots().size() == 1, "Робот добавляется и находится по координатам");

		auto dup = std::make_unique<Robot>();
		dup->setCoordH(2);
		dup->setCoordW(3);
		CHECK_THROWS(gb.addRobot(std::move(dup)), "Нельзя поставить второго робота на занятую клетку");

		auto extracted = gb.releaseRobot(p1Raw);
		CHECK(extracted.get() == p1Raw && gb.getRobots().empty(), "releaseRobot безопасно извлекает робота без удаления");

		Playpen cell(true);
		cell.addStatus(StatusType::Slow);
		cell.addStatus(StatusType::Shield);
		CHECK(cell.getStatuses().size() == 2, "Клетка хранит до 2 статусов");
		CHECK_THROWS(cell.addStatus(StatusType::Burning), "Третий статус на клетку запрещён");
		CHECK_THROWS(cell.setSlowdown(-1), "Отрицательное замедление клетки запрещено");
		Robot r;
		cell.applyStatusesTo(r);
		CHECK(r.getStatuses().has(StatusType::Slow) && r.getStatuses().has(StatusType::Shield), "Клетка накладывает все свои статусы");
		CHECK(cell.getStatuses().size() == 1, "После срабатывания у клетки удаляется один случайный статус");
	}

	std::cout << "--- Способности ---\n";
	{
		GameBoard gb(10, 10);
		auto playerPtr = std::make_unique<Robot>();
		playerPtr->setCoordH(3);
		playerPtr->setCoordW(3);
		playerPtr->setEnergy(100);
		Robot* player = playerPtr.get();
		gb.addRobot(std::move(playerPtr));

		auto e1Ptr = std::make_unique<Robot>();
		e1Ptr->setAlly(false);
		e1Ptr->setCoordH(3);
		e1Ptr->setCoordW(4);
		Robot* e1 = e1Ptr.get();
		gb.addRobot(std::move(e1Ptr));

		auto e2Ptr = std::make_unique<Robot>();
		e2Ptr->setAlly(false);
		e2Ptr->setCoordH(3);
		e2Ptr->setCoordW(6);
		Robot* e2 = e2Ptr.get();
		gb.addRobot(std::move(e2Ptr));

		player->getAbilities().learn(AbilityType::AreaStrike);
		CHECK(player->useAbility(AbilityType::AreaStrike, gb, 0, 0), "AreaStrike применяется");
		CHECK(e1->getHealth() == 85 && e1->getStatuses().has(StatusType::Overload) && e2->getHealth() == 100, "AreaStrike бьёт соседей и накладывает Перегрузку");
		player->getAbilities().upgrade(AbilityType::AreaStrike);
		CHECK(player->getAbilities().get(AbilityType::AreaStrike)->getRange() == 2 && player->getAbilities().get(AbilityType::AreaStrike)->getUpgradeLevel() == 1, "Улучшение AreaStrike увеличивает радиус");

		player->getAbilities().learn(AbilityType::RangedStrike);
		CHECK(!player->useAbility(AbilityType::RangedStrike, gb, 0, 0), "RangedStrike по пустой клетке не срабатывает");
		CHECK(player->useAbility(AbilityType::RangedStrike, gb, 3, 6), "RangedStrike в радиусе 3 срабатывает");
		CHECK(e2->getHealth() == 70 && e2->getStatuses().has(StatusType::Burning), "RangedStrike наносит урон и накладывает Горение");
		player->getAbilities().upgrade(AbilityType::RangedStrike);
		CHECK(player->getAbilities().get(AbilityType::RangedStrike)->getUpgradeLevel() == 1, "Улучшение RangedStrike увеличивает уровень улучшения");

		player->getAbilities().learn(AbilityType::Heal);
		player->setHealth(90);
		player->setEnergy(100);
		CHECK(player->useAbility(AbilityType::Heal, gb, 0, 0), "Heal применяется");
		CHECK(player->getHealth() == 100 && player->getStatuses().has(StatusType::Shield), "Избыточное лечение создаёт Щит");
		player->getAbilities().upgrade(AbilityType::Heal);
		CHECK(player->getAbilities().get(AbilityType::Heal)->getUpgradeLevel() == 1, "Улучшение Heal увеличивает уровень");

		player->getAbilities().learn(AbilityType::Teleport);
		CHECK(!player->useAbility(AbilityType::Teleport, gb, 3, 4), "Teleport на занятую клетку запрещён");
		CHECK(!player->useAbility(AbilityType::Teleport, gb, 9, 9), "Teleport за пределы радиуса 5 запрещён");
		CHECK(player->useAbility(AbilityType::Teleport, gb, 7, 7) && player->getCoordH() == 7 && player->getCoordW() == 7, "Teleport перемещает на свободную клетку");
		int costBefore = player->getAbilities().get(AbilityType::Teleport)->getEnergyCost();
		player->getAbilities().upgrade(AbilityType::Teleport);
		CHECK(player->getAbilities().get(AbilityType::Teleport)->getEnergyCost() == costBefore - 5, "Улучшение Teleport снижает стоимость энергии");
		CHECK(player->getAbilities().hasAll(), "AbilitySet::hasAll возвращает true при всех 4 способностях");
	}

	std::cout << "--- Статусы и Инвентарь ---\n";
	{
		Robot r;
		r.addStatus(std::make_unique<SlowStatus>(1));
		r.addStatus(std::make_unique<SlowStatus>(1));
		CHECK(!r.canMove(), "Замедление блокирует перемещение");
		r.endTurn(); // fresh skip
		r.endTurn(); // 2 -> 1
		CHECK(!r.canMove(), "Два замедления суммируют длительность");
		r.endTurn(); // 1 -> 0
		CHECK(r.canMove(), "После окончания ходов замедление исчезает");

		GameBoard gb(6, 6);
		auto rp = std::make_unique<Robot>();
		rp->setCoordH(1);
		rp->setCoordW(1);
		rp->setEnergy(100);
		rp->getAbilities().learn(AbilityType::Heal);
		Robot* rptr = rp.get();
		gb.addRobot(std::move(rp));
		rptr->addStatus(std::make_unique<OverloadStatus>());
		rptr->addStatus(std::make_unique<OverloadStatus>());
		CHECK(!rptr->useAbility(AbilityType::Heal, gb, 0, 0), "Перегрузка блокирует способность");
		CHECK(rptr->useAbility(AbilityType::Heal, gb, 0, 0), "Несколько перегрузок срабатывают как одна и снимаются");

		Robot b;
		b.addStatus(std::make_unique<BurningStatus>(2, 6));
		b.endTurn(); // fresh
		b.endTurn();
		CHECK(b.getHealth() == 94, "Горение наносит урон в конце хода");
		b.endTurn();
		CHECK(b.getHealth() == 88 && !b.getStatuses().has(StatusType::Burning), "Горение заканчивается через заданное число ходов");

		Robot s;
		s.addStatus(std::make_unique<ShieldStatus>(15));
		s.addStatus(std::make_unique<ShieldStatus>(10));
		s.takeDamage(10);
		CHECK(s.getHealth() == 100 && s.getStatuses().has(StatusType::Shield), "Щит поглощает урон меньше своего заряда");
		s.takeDamage(25);
		CHECK(s.getHealth() == 90 && !s.getStatuses().has(StatusType::Shield), "Суммарный щит поглощает часть урона, остаток идёт в здоровье");

		Robot invRobot;
		invRobot.enableInventory();
		invRobot.setHealth(50);
		invRobot.setEnergy(10);
		invRobot.getInventory()->add(std::make_unique<HealthPotion>());
		invRobot.getInventory()->add(std::make_unique<EnergyCell>());
		invRobot.getInventory()->add(std::make_unique<AttackBoostItem>());
		CHECK(invRobot.getInventory()->size() == 3, "Предметы добавляются в инвентарь");
		invRobot.getInventory()->use(0, invRobot);
		CHECK(invRobot.getHealth() == 90, "HealthPotion восстанавливает здоровье");
		invRobot.getInventory()->use(0, invRobot);
		CHECK(invRobot.getEnergy() == 50, "EnergyCell восстанавливает энергию");
		invRobot.getInventory()->use(0, invRobot);
		CHECK(invRobot.getEffectiveAttack() == 30, "AttackBoostItem временно усиливает атаку");

		invRobot.addStatus(std::make_unique<ItemPickupStatus>());
		CHECK(invRobot.getInventory()->size() == 1, "ItemPickupStatus выдаёт случайный предмет игроку");
		Robot enemyNoInv;
		enemyNoInv.setAlly(false);
		enemyNoInv.addStatus(std::make_unique<ItemPickupStatus>());
		CHECK(enemyNoInv.getInventory() == nullptr, "ItemPickupStatus не создаёт инвентарь врагу");
	}

	std::cout << "--- Завод и ИИ врагов ---\n";
	{
		CHECK_THROWS(Factory(2, 2, 0), "Завод с периодом 0 не создаётся");
		GameBoard gb(8, 8);
		Factory fac(2, 2, 2, 2);
		for (int i = 2; i <= 3; i++) {
			for (int j = 2; j <= 3; j++) {
				gb.board[i][j]->setFactory(&fac);
				gb.board[i][j]->setPass(false);
			}
		}
		fac.tick(gb);
		CHECK(gb.getRobots().empty(), "Завод не создаёт врага раньше срока");
		fac.tick(gb);
		CHECK(gb.getRobots().size() == 1 && gb.getRobots()[0]->getRank() == 2, "Завод создаёт врага заданного ранга рядом с собой");

		EnemyBrain brain;
		Robot* enemy = gb.getRobots()[0];
		enemy->getAbilities().clear();
		enemy->getAbilities().learn(AbilityType::Heal);
		enemy->setHealth(40);
		enemy->setEnergy(100);
		brain.useAbilities(*enemy, gb);
		CHECK(enemy->getHealth() == enemy->getMaxHealth(), "EnemyBrain лечит раненого врага");
	}

	std::cout << "--- Управление и KeyConfig ---\n";
	{
		KeyConfig kc;
		CHECK(kc.loadFromFile("config/controls.cfg"), "Корректный config/controls.cfg загружается");
		CHECK(kc.translate(sf::Keyboard::Key::F5) == CommandType::SaveGame && kc.translate(sf::Keyboard::Key::M) == CommandType::OpenMenu, "Команды сохранения и меню соответствуют файлу");

		std::string validCfg = readFile("config/controls.cfg");
		std::string remapped = validCfg;
		remapped.replace(remapped.find("Left Left"), 9, "Left A");
		writeFile("tmp_controls.cfg", remapped);
		CHECK(kc.loadFromFile("tmp_controls.cfg") && kc.translate(sf::Keyboard::Key::A) == CommandType::Left, "Переназначение клавиш из файла работает");

		std::string dupKey = validCfg;
		dupKey.replace(dupKey.find("Right Right"), 11, "Right Left");
		writeFile("tmp_controls.cfg", dupKey);
		CHECK(!kc.loadFromFile("tmp_controls.cfg") && kc.translate(sf::Keyboard::Key::Left) == CommandType::Left, "Дубликат клавиши отклоняется и включает настройки по умолчанию");

		writeFile("tmp_controls.cfg", validCfg + "Left A\n");
		CHECK(!kc.loadFromFile("tmp_controls.cfg"), "Две клавиши на одну команду отклоняются");

		writeFile("tmp_controls.cfg", validCfg.substr(validCfg.find('\n') + 1));
		CHECK(!kc.loadFromFile("tmp_controls.cfg"), "Неполный набор команд отклоняется");

		writeFile("tmp_controls.cfg", validCfg + "Jump J\n");
		CHECK(!kc.loadFromFile("tmp_controls.cfg"), "Неизвестная команда отклоняется");

		CHECK(!kc.loadFromFile("no_such_controls.cfg"), "Отсутствующий файл конфига отклоняется с откатом на стандартные клавиши");
		std::remove("tmp_controls.cfg");
	}

	std::cout << "--- Сложность и источники уровней ---\n";
	{
		GameModifiers mods;
		mods.rollForDifficulty(Difficulty::Easy);
		CHECK(!mods.hasSingleAbilityPerTurn() && !mods.hasRandomStatusEachTurn() && !mods.hasKeepStatusesBetweenLevels() && !mods.hasForbidAbilityUpgrades(), "На Easy модификаторы не включаются");
		CHECK(mods.getEnemyRankBonus(Difficulty::Easy) == 0 && mods.getEnemyRankBonus(Difficulty::Normal) == 1 && mods.getEnemyRankBonus(Difficulty::Hard) == 2, "Бонус ранга врагов растёт со сложностью");

		mods.rollForDifficulty(Difficulty::Hard);
		int enabled = (mods.hasSingleAbilityPerTurn() ? 1 : 0) + (mods.hasRandomStatusEachTurn() ? 1 : 0)
			+ (mods.hasKeepStatusesBetweenLevels() ? 1 : 0) + (mods.hasForbidAbilityUpgrades() ? 1 : 0);
		CHECK(enabled == 2, "На Hard случайно активируются 2 модификатора");

		FixedLevelGenerator fixed("config/levels.txt");
		CHECK(fixed.getTotalLevels() == 2 && fixed.hasLevel(1) && fixed.hasLevel(2) && !fixed.hasLevel(3), "FixedLevelGenerator считывает уровни из config/levels.txt");
		LevelData l1 = fixed.generate(1, Difficulty::Easy);
		CHECK(l1.board.getH() == 8 && l1.board.getW() == 10 && !l1.factories.empty(), "Фиксированный уровень 1 строится корректно");
		CHECK_THROWS(FixedLevelGenerator("missing_levels.txt"), "Отсутствующий файл уровней вызывает исключение");

		RandomLevelGenerator<3> randGen;
		CHECK(randGen.getTotalLevels() == 3 && randGen.hasLevel(3) && !randGen.hasLevel(4), "RandomLevelGenerator<3> ограничен 3 уровнями");
		LevelData rl1 = randGen.generate(1, Difficulty::Normal);
		LevelData rl3 = randGen.generate(3, Difficulty::Normal);
		CHECK(rl3.board.getRobots()[0]->getRank() > rl1.board.getRobots()[0]->getRank(), "На последующих случайных уровнях ранги врагов выше");

		EndlessLevelGenerator endlessGen;
		CHECK(endlessGen.getTotalLevels() == 0 && endlessGen.hasLevel(100), "EndlessLevelGenerator не ограничен по числу уровней");
	}

	std::cout << "--- Шаблонный класс Game<LevelGenerator> ---\n";
	{
		writeFile("tmp_levels.txt",
			"LEVEL_COUNT 2\n"
			"LEVEL\n6 6\n######\n#..###\n######\n######\n######\n######\n"
			"PLAYER 1 1\nENEMY 1 2 1\nEND_LEVEL\n"
			"LEVEL\n6 6\n######\n#....#\n#....#\n#....#\n#....#\n######\n"
			"PLAYER 1 1\nENEMY 4 4 2\nEND_LEVEL\n");

		Game<FixedLevelGenerator> game(FixedLevelGenerator("tmp_levels.txt"));
		game.startNewGame(Difficulty::Easy);
		CHECK(game.getCurrentLevel() == 1 && game.getController().getMode() == PlayerController::Mode::ChoosingAbility, "В начале игры требуется выбор начальной способности");
		game.processCommand(CommandType::Slot1);
		CHECK(game.getPlayer()->getAbilities().has(AbilityType::AreaStrike) && game.getController().getMode() == PlayerController::Mode::Normal, "Начальная способность изучается и игра переходит в обычный режим");

		// Kill enemy on level 1 to advance to level 2
		int safety = 0;
		while (game.getCurrentLevel() == 1 && !game.isGameOver() && safety < 20) {
			game.processCommand(CommandType::Slot1);
			game.processCommand(CommandType::Right);
			safety++;
		}
		CHECK(game.getCurrentLevel() == 2 && !game.isGameOver(), "Уничтожение всех врагов переводит игрока на следующий уровень");
		CHECK(game.getPlayer()->getAbilities().has(AbilityType::AreaStrike) && game.getPlayer()->getEnergy() == 0, "При переходе сохраняются способности и сбрасывается энергия");

		// Test victory on 1-level file
		writeFile("tmp_one_level.txt",
			"LEVEL_COUNT 1\n"
			"LEVEL\n6 6\n######\n#..###\n######\n######\n######\n######\n"
			"PLAYER 1 1\nENEMY 1 2 1\nEND_LEVEL\n");
		Game<FixedLevelGenerator> winGame(FixedLevelGenerator("tmp_one_level.txt"));
		winGame.startNewGame(Difficulty::Easy);
		winGame.processCommand(CommandType::Slot1);
		for (int i = 0; i < 20 && !winGame.isGameOver(); i++) {
			winGame.processCommand(CommandType::Slot1);
			winGame.processCommand(CommandType::Right);
		}
		CHECK(winGame.isGameOver() && winGame.isVictory(), "Прохождение последнего уровня приводит к победе");

		// Test single-ability-per-turn & forbid-upgrades modifiers via PlayerController
		GameBoard mb(6, 6);
		auto mp = std::make_unique<Robot>();
		mp->setCoordH(1);
		mp->setCoordW(1);
		mp->setEnergy(100);
		mp->getAbilities().learn(AbilityType::Heal);
		Robot* mRaw = mp.get();
		mb.addRobot(std::move(mp));
		PlayerController pc;
		GameModifiers strictMods(true, false, true, true);
		pc.bind(mRaw, &mb, strictMods, nullptr);
		pc.handleCommand(CommandType::Slot3);
		CHECK(pc.hasUsedAbilityThisTurn(), "Первая способность за ход разрешена");
		int enAfterFirst = mRaw->getEnergy();
		pc.handleCommand(CommandType::Slot3);
		CHECK(mRaw->getEnergy() == enAfterFirst, "Модификатор 1-Abil/Turn блокирует вторую способность за ход");
		mRaw->addAbilityChoice();
		pc.handleCommand(CommandType::Slot3);
		CHECK(mRaw->getPendingAbilityChoices() == 1 && mRaw->getAbilities().get(AbilityType::Heal)->getUpgradeLevel() == 0, "Модификатор NoUpgrades запрещает улучшение изученной способности");

		std::remove("tmp_levels.txt");
		std::remove("tmp_one_level.txt");
	}

	std::cout << "--- Сохранение и загрузка (SaveManager) ---\n";
	{
		Game<FixedLevelGenerator> game(FixedLevelGenerator("config/levels.txt"));
		game.startNewGame(Difficulty::Normal);
		game.processCommand(CommandType::Slot2); // learn RangedStrike
		game.processCommand(CommandType::Right);

		SaveManager sm;
		std::string err;
		CHECK(sm.save("tmp_save.txt", game.getMode(), game.getCurrentLevel(), game.getTotalLevels(),
			game.getDifficulty(), game.getModifiers(), game.hasUsedAbilityThisTurn(),
			game.getBoard(), game.getFactories(), game.getPlayer(), err), "SaveManager записывает состояние в файл");

		GameSnapshot snap;
		CHECK(sm.load("tmp_save.txt", snap, err), "SaveManager загружает корректный файл");
		CHECK(snap.mode == GameMode::Fixed && snap.currentLevel == game.getCurrentLevel() && snap.difficulty == Difficulty::Normal, "Метаданные сохранения восстанавливаются верно");

		Game<FixedLevelGenerator> loaded(FixedLevelGenerator("config/levels.txt"));
		loaded.restoreState(std::move(snap));
		CHECK(loaded.getPlayer()->getCoordH() == game.getPlayer()->getCoordH()
			&& loaded.getPlayer()->getCoordW() == game.getPlayer()->getCoordW()
			&& loaded.getPlayer()->getAbilities().has(AbilityType::RangedStrike)
			&& loaded.getBoard().getRobots().size() == game.getBoard().getRobots().size(), "Состояние игрока и поля полностью совпадает после загрузки");

		// Invalid saves must fail without modifying existing snapshot/game
		int hpBefore = loaded.getPlayer()->getHealth();
		GameSnapshot probe;
		CHECK(!sm.load("missing_save.txt", probe, err), "Загрузка несуществующего файла отклоняется");

		writeFile("tmp_bad_save.txt", "BAD_HEADER\n");
		CHECK(!sm.load("tmp_bad_save.txt", probe, err), "Файл с неверным заголовком отклоняется");

		std::string fullSave = readFile("tmp_save.txt");
		writeFile("tmp_bad_save.txt", fullSave.substr(0, fullSave.size() / 2));
		CHECK(!sm.load("tmp_bad_save.txt", probe, err), "Обрезанный файл сохранения отклоняется");
		CHECK(loaded.getPlayer()->getHealth() == hpBefore, "После неудачной загрузки текущая игра не изменяется");

		std::remove("tmp_save.txt");
		std::remove("tmp_bad_save.txt");
	}

	std::cout << "--- Визуализация (шаблон GameVisualizer) ---\n";
	{
		GameVisualizer<StandardRenderStyle> stdVis(768);
		CHECK(stdVis.getViewMode() == ViewMode::Standard && stdVis.getStyleName() == "Standard (Sprites)", "StandardRenderStyle инициализируется корректно");
		stdVis.cycleViewMode();
		CHECK(stdVis.getViewMode() == ViewMode::Enemies, "Переключение режима отображения (Enemies)");
		stdVis.cycleViewMode();
		CHECK(stdVis.getViewMode() == ViewMode::Impassable, "Переключение режима отображения (Impassable)");
		stdVis.cycleViewMode();
		CHECK(stdVis.getViewMode() == ViewMode::StatusCells, "Переключение режима отображения (StatusCells)");
		stdVis.cycleViewMode();
		CHECK(stdVis.getViewMode() == ViewMode::Standard, "Циклический возврат к Standard");

		GameVisualizer<CustomFileRenderStyle> customVis(768);
		CHECK(customVis.getStyleName() == "Custom (File Symbols)" && customVis.getStyleNotice().find("loaded") != std::string::npos, "CustomFileRenderStyle загружает config/visual_config.txt");

		CustomFileRenderStyle fallbackStyle(nullptr, "missing_visual.txt");
		CHECK(fallbackStyle.getNotice().find("built-in") != std::string::npos, "При отсутствии файла визуализации используются встроенные символы");
	}

	std::cout << "--- Логирование (шаблон EventLogger) ---\n";
	{
		std::remove("tmp_single.log");
		std::remove("tmp_info.log");
		std::remove("tmp_err.log");

		int allMask = static_cast<int>(LogLevel::ProgramInfo) | static_cast<int>(LogLevel::GameInfo)
			| static_cast<int>(LogLevel::ProgramError) | static_cast<int>(LogLevel::GameError);

		EventLogger<SingleFileSink> singleLogger(SingleFileSink("tmp_single.log"), allMask);
		singleLogger.log(LogLevel::ProgramInfo, "start");
		singleLogger.log(LogLevel::GameError, "wall hit");
		std::string singleContent = readFile("tmp_single.log");
		CHECK(singleContent.find("[PROGRAM_INFO] start") != std::string::npos
			&& singleContent.find("[GAME_ERROR] wall hit") != std::string::npos, "SingleFileSink пишет все уровни в один файл");

		EventLogger<SplitFileSink> splitLogger(SplitFileSink("tmp_info.log", "tmp_err.log"), allMask);
		splitLogger.log(LogLevel::GameInfo, "player moved");
		splitLogger.log(LogLevel::ProgramError, "load failed");
		splitLogger.toggleLevel(LogLevel::GameInfo);
		splitLogger.log(LogLevel::GameInfo, "filtered out");
		std::string infoContent = readFile("tmp_info.log");
		std::string errContent = readFile("tmp_err.log");
		CHECK(infoContent.find("player moved") != std::string::npos && infoContent.find("filtered out") == std::string::npos, "SplitFileSink пишет информацию отдельно и уважает маску уровней");
		CHECK(errContent.find("load failed") != std::string::npos && errContent.find("player moved") == std::string::npos, "SplitFileSink пишет ошибки в отдельный файл");

		std::remove("tmp_silent.log");
		EventLogger<SingleFileSink> silentLogger(SingleFileSink("tmp_silent.log"), 0);
		silentLogger.log(LogLevel::ProgramInfo, "silent");
		silentLogger.log(LogLevel::ProgramError, "silent err");
		CHECK(!std::ifstream("tmp_silent.log").good(), "При нулевой маске логирования файл не создаётся");

		std::remove("tmp_single.log");
		std::remove("tmp_info.log");
		std::remove("tmp_err.log");
	}

	std::cout << "\nПройдено: " << passed << ", провалено: " << failed << "\n";
	return failed == 0 ? 0 : 1;
}
