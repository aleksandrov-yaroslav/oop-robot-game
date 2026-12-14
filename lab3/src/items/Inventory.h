#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "items/IItem.h"

class Inventory {
public:
	static constexpr std::size_t capacity = 4;

private:
	std::vector<std::unique_ptr<IItem>> items;

public:
	bool add(std::unique_ptr<IItem> item);
	bool use(std::size_t index, Robot& owner);
	void clear();
	std::size_t size() const;
	std::vector<std::string> getNames() const;
	std::vector<ItemType> getTypes() const;
};
