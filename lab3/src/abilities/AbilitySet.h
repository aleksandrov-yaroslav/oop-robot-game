#pragma once
#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include "abilities/AbilityType.h"
#include "abilities/IAbility.h"

class AbilitySet {
private:
	static constexpr std::size_t abilityCount = static_cast<std::size_t>(AbilityType::Count);
	std::array<std::unique_ptr<IAbility>, abilityCount> slots;

	std::size_t indexOf(AbilityType type) const;
	std::unique_ptr<IAbility> create(AbilityType type) const;

public:
	bool has(AbilityType type) const;
	bool hasAll() const;
	void learn(AbilityType type);
	void upgrade(AbilityType type);
	void clear();
	IAbility* get(AbilityType type) const;
	std::string getName(AbilityType type) const;
};
