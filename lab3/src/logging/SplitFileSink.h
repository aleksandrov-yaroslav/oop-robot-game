#pragma once
#include <string>
#include "logging/LogLevel.h"

class SplitFileSink {
private:
	std::string infoFilePath;
	std::string errorFilePath;

public:
	SplitFileSink(const std::string& infoPath = "game_info.log",
				  const std::string& errorPath = "game_errors.log");
	void write(LogLevel level, const std::string& line);
};
