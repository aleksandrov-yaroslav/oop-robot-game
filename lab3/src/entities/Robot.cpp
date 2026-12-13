#include "entities/Robot.h"
#include <algorithm>
#include "entities/GameBoard.h"

int Robot::getHealth() const { return health; }
void Robot::setHealth(int h) {
	if (h < 0) health = 0;
	else if (h > maxHealth) health = maxHealth;
	else health = h;
}

int Robot::getMaxHealth() const { return maxHealth; }
void Robot::setMaxHealth(int mh) {
	if (mh <= 0) throw std::out_of_range("Max health must be positive");
	maxHealth = mh;
	if (health > maxHealth) health = maxHealth;
}

int Robot::getAttack() const { return attack; }
void Robot::setAttack(int att) {
	if (att < 0) throw std::out_of_range("Negative attack");
	attack = att;
}
int Robot::getEffectiveAttack() const { return attack + statuses.getAttackBonus(); }

int Robot::getEnergy() const { return energy; }
void Robot::setEnergy(int energ) {
	if (energ < 0 || energ > maxEnergy) throw std::out_of_range("Energy out of range");
	energy = energ;
}

int Robot::getMaxEnergy() const { return maxEnergy; }
void Robot::setMaxEnergy(int mEnerg) {
	if (mEnerg < 0) throw std::out_of_range("Negative max energy");
	maxEnergy = mEnerg;
	if (energy > maxEnergy) energy = maxEnergy;
}

int Robot::getExp() const { return exp; }
void Robot::setExp(int ex) {
	if (ex < 0) throw std::out_of_range("Negative exp");
	exp = ex;
}

int Robot::getExpNextRank() const { return expNextRank; }
void Robot::setExpNextRank(int enr) {
	if (enr <= 0) throw std::out_of_range("Invalid expNextRank");
	expNextRank = enr;
}

int Robot::getRank() const { return rank; }
void Robot::setRank(int newRank) {
	if (newRank < 1) throw std::out_of_range("Rank must be at least 1");
	rank = newRank;
}

void Robot::scaleToRank(int targetRank) {
	if (targetRank < 1) throw std::out_of_range("Target rank must be at least 1");
	while (rank < targetRank) {
		rank++;
		expNextRank = 100 * rank;
		maxHealth += 15;
		health = maxHealth;
		attack += 5;
		maxEnergy += 10;
	}
}

int Robot::getVelocity() const { return velocity; }
void Robot::setVelocity(int v) {
	if (v < 0) throw std::out_of_range("Negative velocity");
	velocity = v;
}

int Robot::getMaxVelocity() const { return maxVelocity; }
void Robot::setMaxVelocity(int mv) {
	if (mv < 0) throw std::out_of_range("Negative max velocity");
	maxVelocity = mv;
}

int Robot::getCoordH() const { return coordH; }
void Robot::setCoordH(int h) { coordH = h; }

int Robot::getCoordW() const { return coordW; }
void Robot::setCoordW(int w) { coordW = w; }

bool Robot::getAlly() const { return ally; }
void Robot::setAlly(bool a) { ally = a; }

int Robot::getVisibilityRadius() const { return visibilityRadius; }
void Robot::setVisibilityRadius(int v) {
	if (v < 0) throw std::out_of_range("Negative visibility radius");
	visibilityRadius = v;
}

void Robot::takeDamage(int damage) {
	if (damage < 0) throw std::out_of_range("Negative damage");
	setHealth(health - statuses.absorbDamage(damage));
}

void Robot::heal(int amount) {
	if (amount < 0) throw std::out_of_range("Negative healing");
	setHealth(health + amount);
}

bool Robot::spendEnergy(int amount) {
	if (amount < 0) throw std::out_of_range("Negative energy cost");
	if (energy < amount) return false;
	energy -= amount;
	return true;
}

void Robot::restoreEnergy(int amount) {
	if (amount < 0) throw std::out_of_range("Negative energy restore");
	energy = std::min(maxEnergy, energy + amount);
}

void Robot::gainExp(int amount) {
	if (amount < 0) throw std::out_of_range("Negative exp gain");
	exp += amount;
	while (exp >= expNextRank) {
		exp -= expNextRank;
		rankUp();
	}
}

void Robot::rankUp() {
	rank++;
	expNextRank = 100 * rank;
	maxHealth += 10;
	attack += 5;
	maxEnergy += 10;
	pendingAbilityChoices++;
}

int Robot::getPendingAbilityChoices() const { return pendingAbilityChoices; }
void Robot::setPendingAbilityChoices(int count) {
	if (count < 0) throw std::out_of_range("Negative ability choices");
	pendingAbilityChoices = count;
}
void Robot::addAbilityChoice() { pendingAbilityChoices++; }
void Robot::consumeAbilityChoice() {
	if (pendingAbilityChoices == 0) throw std::logic_error("No pending ability choice");
	pendingAbilityChoices--;
}

AbilitySet& Robot::getAbilities() { return abilities; }
const AbilitySet& Robot::getAbilities() const { return abilities; }

bool Robot::useAbility(AbilityType type, GameBoard& board, int targetH, int targetW) {
	IAbility* ability = abilities.get(type);
	if (ability == nullptr) return false;
	if (energy < ability->getEnergyCost()) return false;
	if (!ability->canUse(*this, board, targetH, targetW)) return false;
	if (statuses.blocksAbility()) return false;
	spendEnergy(ability->getEnergyCost());
	ability->use(*this, board, targetH, targetW);
	return true;
}

void Robot::addStatus(std::unique_ptr<IStatus> status) {
	status->onApply(*this);
	statuses.add(std::move(status));
}

void Robot::restoreStatus(std::unique_ptr<IStatus> status, bool isFresh) {
	statuses.addRestored(std::move(status), isFresh);
}

void Robot::clearStatuses() { statuses.clear(); }
const StatusSet& Robot::getStatuses() const { return statuses; }
bool Robot::canMove() const { return !statuses.blocksMovement(); }

void Robot::enableInventory() {
	if (!inventory) inventory = std::make_unique<Inventory>();
}
Inventory* Robot::getInventory() { return inventory.get(); }
const Inventory* Robot::getInventory() const { return inventory.get(); }

void Robot::prepareForNextLevel(bool shouldClearStatuses) {
	energy = levelStartEnergy;
	velocity = maxVelocity;
	if (shouldClearStatuses) statuses.clear();
}

void Robot::endTurn() {
	restoreEnergy(energyPerTurn);
	takeDamage(statuses.endTurn());
	velocity = maxVelocity;
}

void Robot::meetRobot(Robot* target) {
	if (target->getAlly() == ally) {
		target->heal(energy);
	} else {
		target->takeDamage(getEffectiveAttack());
	}
}
