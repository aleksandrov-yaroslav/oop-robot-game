#pragma once
#include <memory>
#include <string>
#include "statuses/IStatus.h"

class StatusCreator {
public:
	std::unique_ptr<IStatus> create(StatusType type) const;
	std::unique_ptr<IStatus> createFromParams(const std::string& name, int firstParam, int secondParam) const;
	bool parseType(const std::string& name, StatusType& outType) const;
	std::string typeToName(StatusType type) const;
};
