#include "statuses/ItemPickupStatus.h"
#include "items/ItemCreator.h"
#include "entities/Robot.h"

void ItemPickupStatus::onApply(Robot& owner) {
	Inventory* inventory = owner.getInventory();
	if (inventory == nullptr) return;
	ItemCreator creator;
	inventory->add(creator.createRandom());
}
