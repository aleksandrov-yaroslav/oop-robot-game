#include "entities/Playpen.h"
#include <stdexcept>
#include "entities/Robot.h"
#include "statuses/StatusCreator.h"

Playpen::Playpen(bool isPassable) : pass(isPassable) {}

bool Playpen::getPass() const { return pass; }
void Playpen::setPass(bool isPassable) { pass = isPassable; }

void Playpen::setSlowdown(int value) {
	if (value < 0) throw std::invalid_argument("Negative cell slowdown");
	slowdown = value;
}
int Playpen::getSlowdown() const { return slowdown; }

bool Playpen::getExplored() const { return isExplored; }
void Playpen::setExplored(bool explored) { isExplored = explored; }

bool Playpen::getVisible() const { return isVisible; }
void Playpen::setVisible(bool visible) { isVisible = visible; }

Factory* Playpen::getFactory() const { return factory; }
void Playpen::setFactory(Factory* fac) { factory = fac; }

void Playpen::addStatus(StatusType type) {
	if (statuses.size() >= maxStatuses) throw std::length_error("Cell cannot hold more than two statuses");
	statuses.push_back(type);
}

void Playpen::clearStatuses() { statuses.clear(); }

const std::vector<StatusType>& Playpen::getStatuses() const { return statuses; }

void Playpen::applyStatusesTo(Robot& robot) {
	if (statuses.empty()) return;
	StatusCreator creator;
	for (StatusType type : statuses) robot.addStatus(creator.create(type));
	std::uniform_int_distribution<std::size_t> pick(0, statuses.size() - 1);
	statuses.erase(statuses.begin() + static_cast<std::ptrdiff_t>(pick(generator)));
}
