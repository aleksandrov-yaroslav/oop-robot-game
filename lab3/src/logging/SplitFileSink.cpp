#include "logging/SplitFileSink.h"
#include <fstream>

SplitFileSink::SplitFileSink(const std::string& infoPath, const std::string& errorPath)
	: infoFilePath(infoPath), errorFilePath(errorPath) {}

void SplitFileSink::write(LogLevel level, const std::string& line) {
	bool isError = (level == LogLevel::ProgramError || level == LogLevel::GameError);
	const std::string& targetPath = isError ? errorFilePath : infoFilePath;
	std::ofstream out(targetPath, std::ios::app);
	if (out.is_open()) out << line << "\n";
}
