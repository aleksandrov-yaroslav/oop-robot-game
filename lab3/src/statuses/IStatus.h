#pragma once
#include <string>
#include "statuses/StatusType.h"

class Robot;

class IStatus {
public:
	virtual ~IStatus() = default;
	virtual StatusType getType() const = 0;
	virtual std::string getName() const = 0;
	virtual void onApply(Robot& owner) = 0;
	virtual void absorb(const IStatus& other) = 0;
	virtual bool blocksMovement() const = 0;
	virtual bool blocksAbility() = 0;
	virtual int absorbDamage(int damage) = 0;
	virtual int attackBonus() const = 0;
	virtual int onTurnEnd() = 0;
	virtual bool isExpired() const = 0;
	virtual std::string serialize() const = 0;
};
