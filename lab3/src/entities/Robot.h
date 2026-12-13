#pragma once
#include <memory>
#include <stdexcept>
#include "abilities/AbilitySet.h"
#include "items/Inventory.h"
#include "statuses/StatusSet.h"

class GameBoard;

class Robot {
private:
	static constexpr int energyPerTurn = 10;
	static constexpr int levelStartEnergy = 0;

	int health = 100;
	int maxHealth = 100;
	int attack = 20;
	int energy = 50;
	int maxEnergy = 100;
	int exp = 0;
	int rank = 1;
	int expNextRank = 100;
	bool ally = true;
	int coordH = 0;
	int coordW = 0;
	int velocity = 2;
	int maxVelocity = 2;
	int visibilityRadius = 2;
	int pendingAbilityChoices = 0;
	AbilitySet abilities;
	StatusSet statuses;
	std::unique_ptr<Inventory> inventory;

	void rankUp();

public:
	Robot() = default;

	int getHealth() const;
	void setHealth(int h);
	int getMaxHealth() const;
	void setMaxHealth(int mh);

	int getAttack() const;
	void setAttack(int att);
	int getEffectiveAttack() const;

	int getEnergy() const;
	void setEnergy(int energ);
	int getMaxEnergy() const;
	void setMaxEnergy(int mEnerg);

	int getExp() const;
	void setExp(int ex);
	int getExpNextRank() const;
	void setExpNextRank(int enr);
	int getRank() const;
	void setRank(int newRank);
	void scaleToRank(int targetRank);

	int getVelocity() const;
	void setVelocity(int v);
	int getMaxVelocity() const;
	void setMaxVelocity(int mv);

	int getCoordH() const;
	void setCoordH(int h);
	int getCoordW() const;
	void setCoordW(int w);

	bool getAlly() const;
	void setAlly(bool a);

	int getVisibilityRadius() const;
	void setVisibilityRadius(int v);

	void takeDamage(int damage);
	void heal(int amount);
	bool spendEnergy(int amount);
	void restoreEnergy(int amount);
	void gainExp(int amount);

	int getPendingAbilityChoices() const;
	void setPendingAbilityChoices(int count);
	void addAbilityChoice();
	void consumeAbilityChoice();

	AbilitySet& getAbilities();
	const AbilitySet& getAbilities() const;
	bool useAbility(AbilityType type, GameBoard& board, int targetH, int targetW);

	void addStatus(std::unique_ptr<IStatus> status);
	void restoreStatus(std::unique_ptr<IStatus> status, bool isFresh);
	void clearStatuses();
	const StatusSet& getStatuses() const;
	bool canMove() const;

	void enableInventory();
	Inventory* getInventory();
	const Inventory* getInventory() const;

	void prepareForNextLevel(bool shouldClearStatuses);
	void endTurn();
	void meetRobot(Robot* target);
};
