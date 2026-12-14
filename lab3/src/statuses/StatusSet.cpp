#include "statuses/StatusSet.h"
#include <algorithm>

void StatusSet::removeExpired() {
	entries.erase(std::remove_if(entries.begin(), entries.end(),
								 [](const Entry& entry) { return entry.status->isExpired(); }),
				  entries.end());
}

void StatusSet::add(std::unique_ptr<IStatus> status) {
	if (status->isExpired()) return;
	for (Entry& entry : entries) {
		if (entry.status->getType() == status->getType()) {
			entry.status->absorb(*status);
			return;
		}
	}
	entries.push_back({std::move(status), true});
}

void StatusSet::addRestored(std::unique_ptr<IStatus> status, bool isFresh) {
	if (status->isExpired()) return;
	entries.push_back({std::move(status), isFresh});
}

void StatusSet::clear() { entries.clear(); }

bool StatusSet::has(StatusType type) const {
	return std::any_of(entries.begin(), entries.end(),
					   [type](const Entry& entry) { return entry.status->getType() == type; });
}

bool StatusSet::blocksMovement() const {
	return std::any_of(entries.begin(), entries.end(),
					   [](const Entry& entry) { return entry.status->blocksMovement(); });
}

bool StatusSet::blocksAbility() {
	bool isBlocked = false;
	for (Entry& entry : entries) {
		if (entry.status->blocksAbility()) isBlocked = true;
	}
	removeExpired();
	return isBlocked;
}

int StatusSet::absorbDamage(int damage) {
	for (Entry& entry : entries) {
		damage = entry.status->absorbDamage(damage);
	}
	removeExpired();
	return damage;
}

int StatusSet::getAttackBonus() const {
	int totalBonus = 0;
	for (const Entry& entry : entries) totalBonus += entry.status->attackBonus();
	return totalBonus;
}

int StatusSet::endTurn() {
	int periodicDamage = 0;
	for (Entry& entry : entries) {
		if (entry.isFresh) {
			entry.isFresh = false;
			continue;
		}
		periodicDamage += entry.status->onTurnEnd();
	}
	removeExpired();
	return periodicDamage;
}

std::vector<std::string> StatusSet::getNames() const {
	std::vector<std::string> names;
	for (const Entry& entry : entries) names.push_back(entry.status->getName());
	return names;
}

std::vector<std::string> StatusSet::serializeEntries() const {
	std::vector<std::string> result;
	for (const Entry& entry : entries) {
		result.push_back(entry.status->serialize() + " " + (entry.isFresh ? "1" : "0"));
	}
	return result;
}
