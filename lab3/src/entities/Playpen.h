#pragma once
#include <cstddef>
#include <random>
#include <vector>
#include "statuses/StatusType.h"

class Factory;
class Robot;

class Playpen {
private:
	static constexpr std::size_t maxStatuses = 2;
	bool pass = true;
	int slowdown = 1;
	bool isExplored = false;
	bool isVisible = false;
	Factory* factory = nullptr;
	std::vector<StatusType> statuses;
	std::minstd_rand generator{std::random_device{}()};

public:
	explicit Playpen(bool isPassable = true);

	bool getPass() const;
	void setPass(bool isPassable);

	void setSlowdown(int value);
	int getSlowdown() const;

	bool getExplored() const;
	void setExplored(bool explored);

	bool getVisible() const;
	void setVisible(bool visible);

	Factory* getFactory() const;
	void setFactory(Factory* fac);

	void addStatus(StatusType type);
	void clearStatuses();
	const std::vector<StatusType>& getStatuses() const;
	void applyStatusesTo(Robot& robot);
};
