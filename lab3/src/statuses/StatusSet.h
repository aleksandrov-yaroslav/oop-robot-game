#pragma once
#include <memory>
#include <string>
#include <vector>
#include "statuses/IStatus.h"

class StatusSet {
private:
	struct Entry {
		std::unique_ptr<IStatus> status;
		bool isFresh;
	};
	std::vector<Entry> entries;

	void removeExpired();

public:
	void add(std::unique_ptr<IStatus> status);
	void addRestored(std::unique_ptr<IStatus> status, bool isFresh);
	void clear();
	bool has(StatusType type) const;
	bool blocksMovement() const;
	bool blocksAbility();
	int absorbDamage(int damage);
	int getAttackBonus() const;
	int endTurn();
	std::vector<std::string> getNames() const;
	std::vector<std::string> serializeEntries() const;
};
