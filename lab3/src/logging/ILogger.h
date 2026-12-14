#pragma once
#include <string>
#include "logging/LogLevel.h"

class ILogger {
public:
	virtual ~ILogger() = default;
	virtual void log(LogLevel level, const std::string& message) = 0;
	virtual void setEnabledMask(int mask) = 0;
	virtual int getEnabledMask() const = 0;
	virtual bool isEnabled(LogLevel level) const = 0;
	virtual void toggleLevel(LogLevel level) = 0;
};
