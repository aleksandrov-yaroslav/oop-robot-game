#pragma once
#include <memory>
#include <random>
#include "items/IItem.h"
#include "items/ItemType.h"

class ItemCreator {
private:
	std::mt19937 generator{std::random_device{}()};

public:
	std::unique_ptr<IItem> create(ItemType type) const;
	std::unique_ptr<IItem> createRandom();
};
