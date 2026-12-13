#pragma once
#include <string>
#include "items/ItemType.h"

class Robot;

class IItem {
public:
	virtual ~IItem() = default;
	virtual ItemType getType() const = 0;
	virtual std::string getName() const = 0;
	virtual void use(Robot& user) = 0;
};
