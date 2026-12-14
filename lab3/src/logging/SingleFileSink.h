#pragma once
#include <string>
#include "logging/LogLevel.h"

class SingleFileSink {
private:
	std::string filePath;

public:
	explicit SingleFileSink(const std::string& path = "game.log");
	void write(LogLevel level, const std::string& line);
};
