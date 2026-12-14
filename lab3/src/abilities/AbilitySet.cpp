#include "abilities/AbilitySet.h"
#include <stdexcept>
#include "abilities/AreaStrike.h"
#include "abilities/HealAbility.h"
#include "abilities/RangedStrike.h"
#include "abilities/TeleportAbility.h"

std::size_t AbilitySet::indexOf(AbilityType type) const {
	std::size_t index = static_cast<std::size_t>(type);
	if (index >= abilityCount) throw std::invalid_argument("Unknown ability type");
	return index;
}

std::unique_ptr<IAbility> AbilitySet::create(AbilityType type) const {
	switch (type) {
		case AbilityType::AreaStrike: return std::make_unique<AreaStrike>();
		case AbilityType::RangedStrike: return std::make_unique<RangedStrike>();
		case AbilityType::Heal: return std::make_unique<HealAbility>();
		case AbilityType::Teleport: return std::make_unique<TeleportAbility>();
		default: break;
	}
	throw std::invalid_argument("Unknown ability type");
}

bool AbilitySet::has(AbilityType type) const { return slots[indexOf(type)] != nullptr; }

bool AbilitySet::hasAll() const {
	for (const auto& slot : slots) {
		if (slot == nullptr) return false;
	}
	return true;
}

void AbilitySet::learn(AbilityType type) {
	if (has(type)) throw std::logic_error("Ability is already learned");
	slots[indexOf(type)] = create(type);
}

void AbilitySet::upgrade(AbilityType type) {
	if (!has(type)) throw std::logic_error("Cannot upgrade an unknown ability");
	slots[indexOf(type)]->upgrade();
}

void AbilitySet::clear() {
	for (auto& slot : slots) slot.reset();
}

IAbility* AbilitySet::get(AbilityType type) const { return slots[indexOf(type)].get(); }

std::string AbilitySet::getName(AbilityType type) const {
	return has(type) ? get(type)->getName() : create(type)->getName();
}
