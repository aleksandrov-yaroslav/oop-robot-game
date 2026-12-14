#include "statuses/StatusCreator.h"
#include <stdexcept>
#include "statuses/AttackBoostStatus.h"
#include "statuses/BurningStatus.h"
#include "statuses/ItemPickupStatus.h"
#include "statuses/OverloadStatus.h"
#include "statuses/ShieldStatus.h"
#include "statuses/SlowStatus.h"

std::unique_ptr<IStatus> StatusCreator::create(StatusType type) const {
	switch (type) {
		case StatusType::Slow: return std::make_unique<SlowStatus>();
		case StatusType::Overload: return std::make_unique<OverloadStatus>();
		case StatusType::Burning: return std::make_unique<BurningStatus>(3);
		case StatusType::Shield: return std::make_unique<ShieldStatus>(20);
		case StatusType::ItemPickup: return std::make_unique<ItemPickupStatus>();
		case StatusType::AttackBoost: return std::make_unique<AttackBoostStatus>(10, 3);
		default: break;
	}
	throw std::invalid_argument("Unknown status type");
}

std::unique_ptr<IStatus> StatusCreator::createFromParams(const std::string& name, int firstParam, int secondParam) const {
	if (name == "Slow") return std::make_unique<SlowStatus>(firstParam);
	if (name == "Overload") return std::make_unique<OverloadStatus>();
	if (name == "Burning") return std::make_unique<BurningStatus>(firstParam, secondParam);
	if (name == "Shield") return std::make_unique<ShieldStatus>(firstParam);
	if (name == "AttackBoost") return std::make_unique<AttackBoostStatus>(firstParam, secondParam);
	throw std::invalid_argument("Unknown serialized status: " + name);
}

bool StatusCreator::parseType(const std::string& name, StatusType& outType) const {
	if (name == "Slow") { outType = StatusType::Slow; return true; }
	if (name == "Overload") { outType = StatusType::Overload; return true; }
	if (name == "Burning") { outType = StatusType::Burning; return true; }
	if (name == "Shield") { outType = StatusType::Shield; return true; }
	if (name == "ItemPickup") { outType = StatusType::ItemPickup; return true; }
	if (name == "AttackBoost") { outType = StatusType::AttackBoost; return true; }
	return false;
}

std::string StatusCreator::typeToName(StatusType type) const {
	switch (type) {
		case StatusType::Slow: return "Slow";
		case StatusType::Overload: return "Overload";
		case StatusType::Burning: return "Burning";
		case StatusType::Shield: return "Shield";
		case StatusType::ItemPickup: return "ItemPickup";
		case StatusType::AttackBoost: return "AttackBoost";
		default: return "Unknown";
	}
}
