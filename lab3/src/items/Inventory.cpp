#include "items/Inventory.h"
#include <stdexcept>

bool Inventory::add(std::unique_ptr<IItem> item) {
	if (item == nullptr) throw std::invalid_argument("Null item");
	if (items.size() >= capacity) return false;
	items.push_back(std::move(item));
	return true;
}

bool Inventory::use(std::size_t index, Robot& owner) {
	if (index >= items.size()) return false;
	std::unique_ptr<IItem> item = std::move(items[index]);
	items.erase(items.begin() + static_cast<std::ptrdiff_t>(index));
	item->use(owner);
	return true;
}

void Inventory::clear() { items.clear(); }

std::size_t Inventory::size() const { return items.size(); }

std::vector<std::string> Inventory::getNames() const {
	std::vector<std::string> names;
	for (const std::unique_ptr<IItem>& item : items) names.push_back(item->getName());
	return names;
}

std::vector<ItemType> Inventory::getTypes() const {
	std::vector<ItemType> types;
	for (const std::unique_ptr<IItem>& item : items) types.push_back(item->getType());
	return types;
}
