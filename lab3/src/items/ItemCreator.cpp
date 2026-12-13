#include "items/ItemCreator.h"
#include <stdexcept>
#include "items/AttackBoostItem.h"
#include "items/EnergyCell.h"
#include "items/HealthPotion.h"

std::unique_ptr<IItem> ItemCreator::create(ItemType type) const {
	switch (type) {
		case ItemType::HealthPotion: return std::make_unique<HealthPotion>();
		case ItemType::EnergyCell: return std::make_unique<EnergyCell>();
		case ItemType::AttackBoost: return std::make_unique<AttackBoostItem>();
		default: break;
	}
	throw std::invalid_argument("Unknown item type");
}

std::unique_ptr<IItem> ItemCreator::createRandom() {
	std::uniform_int_distribution<> typeIndex(0, static_cast<int>(ItemType::Count) - 1);
	return create(static_cast<ItemType>(typeIndex(generator)));
}
